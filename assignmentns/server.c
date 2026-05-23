#include <stdio.h>
#include <sys/types.h> 
#include <sys/socket.h>
#include <netinet/in.h>
#include <ctype.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <stdbool.h>

/* displays error messages from system calls */
void error(char *msg)
{
    perror(msg);
    exit(1);
}

pthread_rwlock_t mut = PTHREAD_RWLOCK_INITIALIZER; /* the lock for the firewall rules */

struct firewallRules_t *allRules = NULL;

struct connection_t {
    int ipaddr[4];
    int port;
    struct connection_t *next;
};
    
struct firewallRule_t {
    int ipaddr1[4];
    int ipaddr2[4];
    int port1;
    int port2;
    pthread_rwlock_t connectionLock; /* the lock */
    struct connection_t *connections;
};

struct firewallRules_t {
    struct firewallRule_t *rule;
    struct firewallRules_t *next;
};

struct requestList_t {
    char *request;
    struct requestList_t *next;
};

struct requestList_t *firstRequest = NULL;
struct requestList_t *lastRequest = NULL;
    
pthread_rwlock_t req_mut = PTHREAD_RWLOCK_INITIALIZER; /* the lock for the requests */

    
int compareIPAddresses (int *ipaddr1, int *ipaddr2) {
    int i;

    if ((ipaddr1[0] == -1) && (ipaddr2[0] == -1)) {
	return 0;
    }
    for (i = 0; i < 4; i++) {
	if (ipaddr1[i] > ipaddr2[i]) {
	    return 1;
	}
	else if (ipaddr1[i] < ipaddr2[i]) {
	    return -1;
	}
    }
    return 0;
}

void printIPaddress (int *ipaddr) {
	printf ("%d.%d.%d.%d", ipaddr[0],
		ipaddr[1],
		ipaddr[2],
		ipaddr[3]);
}

char *printIPAddressToString(int *ipaddr) {
    char *buffer;

    buffer = malloc(21);
    snprintf (buffer, 21, "%d.%d.%d.%d", ipaddr[0],
		ipaddr[1],
		ipaddr[2],
		ipaddr[3]);

    return buffer;
}
    

char *printRuleToString (char *result, struct firewallRule_t *rule) {
    char tmp[9], buffer[80], *ipAddressString;

    sprintf (buffer, "Rule: %d.%d.%d.%d", rule->ipaddr1[0],
		rule->ipaddr1[1],
		rule->ipaddr1[2],
		rule->ipaddr1[3]);
	if (rule->ipaddr2[0] != -1) {
	    strcat (buffer, "-");
	    ipAddressString = printIPAddressToString(rule->ipaddr2);
	    strcat(buffer, ipAddressString);
	    free(ipAddressString);
	}
	snprintf (tmp, 8, " %d", rule->port1);
	if (rule->port2 != -1) {
	    strcat(tmp, "-");
	    strcat(buffer, tmp);
	    snprintf (tmp, 8,"%d\n", rule->port2);
	}
	else
	    strcat(tmp, "\n");
	strcat(buffer, tmp);
	result = realloc(result, strlen(result) + strlen(buffer) + 1);
	strcat(result, buffer);
	return result;
}

char *printQueryToString(char *result, struct connection_t *connection) {
    char buffer[50], tmp[6], *ipAddressString;

    ipAddressString = printIPAddressToString(connection->ipaddr);
    snprintf (buffer, 50, "Query: %s", ipAddressString);
    free(ipAddressString);
    strcat(buffer, " ");
    snprintf (tmp, 6, "%d", connection->port);
    strcat(buffer, tmp);
    result = realloc(result, strlen(result) + strlen(buffer) + 1);
    strcat(result, buffer);
    return result;
}

/* parses one IP address. Returns NULL if text does not start with a valid IP address, and a pointer  to the first character after the valid IP address otherwise */
char *parseIPaddress (int *ipaddr, char *text) {
    char *oldPos, *newPos;
    long int addr;
    int i;

    oldPos = text;
    for (i = 0; i <4; i++) {
	if (oldPos == NULL || *oldPos < '0' || *oldPos > '9') {
	    return NULL;
	}
	addr = strtol(oldPos, &newPos, 10);
	if (newPos == oldPos) {
	    return NULL;
	}
	if ((addr < 0)  || addr > 255) {
	    ipaddr[0] = -1;
	    return NULL;
	}
	if (i < 3) {
	    if ((newPos == NULL) || (*newPos != '.')) {
		ipaddr[0] = -1;
		return NULL;
	    }
	    else newPos++;
	}
	else if ((newPos == NULL) || ((*newPos != ' ') && (*newPos != '-'))) {
	    ipaddr[0] = -1;
	    return NULL;
        }
	ipaddr[i] = addr;
	oldPos = newPos;
    }
    return newPos;
}

char *parsePort (int *port, char *text) {
    char *newPos;

    
    if ((text == NULL) || (*text < '0') || (*text > '9')) {
	 return NULL;
     }
    *port = strtol(text, &newPos, 10);
    if (newPos == text) {
	*port = -1;
	return NULL;
    }
    if ((*port < 0) || (*port > 65535)) {
	*port = -1;
	return NULL;
    }
    return newPos;
}
	

struct firewallRule_t *readRule (char * line) {
    struct firewallRule_t *newRule;
    char *pos;

    // parse IP addresses 
    newRule = malloc (sizeof(struct firewallRule_t));
    pos = parseIPaddress (newRule->ipaddr1, line);
    if ((pos == NULL) || (newRule->ipaddr1[0] == -1)) {
	free (newRule);
	return NULL;
    }
    if (*pos == '-') {
	// read second IP address
	pos = parseIPaddress (newRule->ipaddr2, pos+1);
	if ((pos == NULL) || (newRule->ipaddr2[0] == -1)) {
	    free (newRule);
	    return NULL;
	}
    
	if (compareIPAddresses (newRule->ipaddr1, newRule->ipaddr2) != -1) {
	    free(newRule);
	    return NULL;
	}
    }
    else {
	newRule->ipaddr2[0] = -1;
    }
    if (*pos != ' ') {
	free(newRule);
	return NULL;
    }
    else pos++;

    // parse ports
    pos = parsePort (&(newRule->port1), pos);
    if ((pos == NULL) || (newRule->port1 == -1)) {
	free(newRule);
	return NULL;
    }
    if ((*pos == '\n') || (*pos == '\0')) {
	newRule->port2 = -1;
	pthread_rwlock_init(&(newRule->connectionLock), NULL);
	newRule->connections = NULL;
	return newRule;
    }
    if (*pos != '-') {
	free(newRule);
	return NULL;
    }
    
    pos++;
    pos = parsePort (&(newRule->port2), pos);
    if ((pos == NULL) || (newRule->port2 == -1)) {
	free(newRule);
	return NULL;
    }
    if (newRule->port2 <= newRule->port1) {
	free(newRule);
	return NULL;
    }
    if ((*pos == '\n') || (*pos == '\0')) {
	newRule->connections = NULL;
	pthread_rwlock_init(&(newRule->connectionLock), NULL);
	return newRule;
    }
    free(newRule);
    return NULL;
}


int checkPort (int port1, int port2, int port) {
    if (port == port1) {
	return 0;
    }
    else if (port < port1) {
	return -1;
    }
    else if (port2 == -1 || port > port2) {
	return 1;
    }
    else {
	return 0;
    }
}
    
bool checkIPAddress (int *ipaddr1, int *ipaddr2, int *ipaddr) {
    int res;
    
    res =  compareIPAddresses (ipaddr, ipaddr1);
    if (compareIPAddresses (ipaddr, ipaddr1) == 0) {
	return true;
    }
    else if (ipaddr2[0] == -1) {
	    return false;
    }
    else if (res  == -1) {
	    return false;
    }
    else if (compareIPAddresses (ipaddr, ipaddr2) <= 0) {
	return true;
    }
    else {
	return false;
    }
}

int checkConnection (char *pos) {
    bool packetAccepted = false;
    struct firewallRules_t *current;
    struct connection_t *newConnection;
    int res;
    
    newConnection = malloc(sizeof(struct connection_t));
    pos = parseIPaddress (newConnection->ipaddr, pos);
    if ((pos == NULL) || (newConnection->ipaddr[0] == -1)) {
	free (newConnection);
	return -1;
    }

    pos++;

    pos = parsePort (&(newConnection->port), pos);
    if ((pos == NULL) || (newConnection->port == -1) || ((*pos != '\0' && *pos != '\n'))) {
	free (newConnection);
	return -1;
    }
    pthread_rwlock_rdlock (&mut); /* lock exclusive access to rule list */
    current = allRules;
    while(current && !packetAccepted) {
	res = checkPort (current->rule->port1, current->rule->port2, newConnection->port);
	if (res == 0) {
	    packetAccepted = checkIPAddress (current->rule->ipaddr1, current->rule->ipaddr2, newConnection->ipaddr);
	}
	if (!packetAccepted) {
	    current = current->next;
	}
    }
    if (packetAccepted) {
	pthread_rwlock_wrlock(&(current->rule->connectionLock));
	newConnection->next = current->rule->connections;
	current->rule->connections = newConnection;
	pthread_rwlock_unlock(&(current->rule->connectionLock));
	pthread_rwlock_unlock (&mut); /* lock exclusive access to rule list */
	return 1;
    }
    else {
	pthread_rwlock_unlock (&mut); /* lock exclusive access to rule list */
	free(newConnection);
	return 0;
    }
}


char *deleteRule (char *pos) {
    struct firewallRule_t *rule;
    struct firewallRules_t *currentRule, *nextRule, *prevRule;
    struct connection_t *tmp, *nextConnection;
    bool ruleFound = false;
    char *result;

    rule = readRule(pos);
    if (rule == NULL) {
	result = "Invalid rule";
	return result;
    }

    pthread_rwlock_wrlock (&mut); /* lock exclusive access to rule list */
    currentRule = allRules;
    prevRule = NULL;
    while (currentRule && !ruleFound) {
	nextRule = currentRule->next;
	if ((compareIPAddresses(rule->ipaddr1, currentRule->rule->ipaddr1) == 0) &&
	    (compareIPAddresses(rule->ipaddr2, currentRule->rule->ipaddr2) == 0) &&
	    (rule->port1 == currentRule->rule->port1) && 
	    (rule->port2 == currentRule->rule->port2)) {
	    if (prevRule == NULL) {
		allRules = nextRule;
	    }
	    else {
		prevRule->next = nextRule;
	    }
	    pthread_rwlock_unlock (&mut); /* lock exclusive access to rule list */
	    tmp = currentRule->rule->connections;
	    while (tmp) {
		nextConnection = tmp->next;
		free(tmp);
		tmp = nextConnection;
	    }
	    free(currentRule->rule);
	    free(currentRule);
	    ruleFound = true;
	    result = "Rule deleted";
	}
	prevRule = currentRule;
	currentRule = nextRule;
    }
    if (!ruleFound) {
	pthread_rwlock_unlock (&mut); /* lock exclusive access to rule list */
	result = "Rule not found";
    }
    free(rule);
    return result;
}
	    
		    
char *readArgs (int argc, char **argv, size_t *bufsize) {
    int i;
    char *buffer;

    *bufsize = 1;
    for (i = 4; i < argc; i++) {
	if (i == 4) {
	    *bufsize = *bufsize + strlen(argv[i]);
	}
	else {
	    *bufsize = *bufsize + strlen(argv[i]) + 1;
	}
    }
    
    buffer = malloc(*bufsize);
    buffer[0]='\0';
    for (i = 4; i < argc; i++) {
	if (i == 4) {
	    strcat(buffer, " ");
	}
	buffer = strcat (buffer, argv[i]);
    }
    return buffer;
}

char readCommand (int sockfd) {
    char command;
    int n;

    n = read(sockfd, &command, 1);
    if (n != 1) {
	command = '\0';
    }
    return command;
}


char *readRequest(int sockfd) {
    size_t bufsize;
    int res;
    char *buffer;

    res = read(sockfd, &bufsize, sizeof(size_t));
    if (res != sizeof(size_t)) {
	fprintf (stderr, "Could not read request size\n");
	return NULL;
    }

    buffer = malloc(bufsize+1);
    if (buffer) {
	buffer[bufsize]  = '\0';
	res = read(sockfd, buffer, bufsize);
	if (res < 0) {
	    fprintf (stderr, "Could not read arguments from socket\n");
	    free(buffer);
	    return NULL;
	}
    }
    return buffer;
}    

int writeResult (bool useStdIn, int sockfd, char *buffer, size_t bufsize) {
    int n;

    if (useStdIn) {
	if (strcmp(buffer, "Done") != 0) {
	printf ("%s\n", buffer);
	}
	return 0;
    }
    else {
	n = write(sockfd, &bufsize, sizeof(size_t));
	if (n < 0) {
	    fprintf (stderr, "ERROR writing to result\n");
	    return -1;
	}

	n = write(sockfd, buffer, bufsize);
	if (n != bufsize) {
	    fprintf (stderr, "Couldn't write %ld bytes, wrote %d bytes\n", bufsize, n);
	    return -1;
	}
	return 0;
    }
}

char *skipSpace (char *request) {
    char c;
    
    if ((request == NULL) || (strlen(request) <= 1)) {
	return NULL;
    }
    c = request[1];
    if (c == ' ') {
	return (request + 2);
    }
    else {
	return NULL;
    }
}

bool isWhiteSpace (char* request){
    bool res;
    char c;

    res = true;
    while ((c  = *request) != '\0') {
	res = res && isspace(c);
	request++;
    }
    return res;
}

void deleteAllLists () {
    struct firewallRules_t *tmp;
    struct connection_t *temp;
    struct requestList_t *req;

    while (allRules)  {
	tmp = allRules->next;
	while(allRules->rule->connections) {
	    temp = allRules->rule->connections->next;
	    free(allRules->rule->connections);
	    allRules->rule->connections = temp;
	}
	free(allRules->rule);
	free(allRules);
	allRules = tmp;
    }

    while(firstRequest) {
	req = firstRequest->next;
	free(firstRequest->request);
	free(firstRequest);
	firstRequest = req;
    }
}

char *processRequest (char *request) {
  int res;
  struct firewallRule_t *newRule;
  struct firewallRules_t *newRuleElem, *tmp;
  struct connection_t *temp;
  struct requestList_t *newRequest, *req;
  char *result;
  char command;

  /* add request to list of requests */
  newRequest = malloc(sizeof(struct requestList_t));
  if (!newRequest) {
      fprintf (stderr, "Cannot allocate memory, exiting!\n");
      exit (1);
  }
  newRequest->request = strdup(request);
  // fprintf (stderr, "Have request %s\n", newRequest->request);
  //  newRequest->request[strlen(request)-1] = '\0';
  if (!newRequest->request) {
      fprintf (stderr, "Cannot allocate memory, exiting!\n");
      exit (1);
  }
  newRequest->next = NULL;
  pthread_rwlock_wrlock (&req_mut); /* lock exclusive access to rule list */
  if (firstRequest == NULL) {
      firstRequest = newRequest;
  }
  else {
      lastRequest->next = newRequest;
  }
  lastRequest = newRequest;
  pthread_rwlock_unlock(&req_mut);


  if ((request == NULL) || (strlen(request) == 0)) {
      result = strdup("Illegal request");
      return result;
  }

  command = request[0];
  switch (command) {
  case 'A':
      request = skipSpace(request);
      if (request == NULL) {
	  result = strdup("Invalid rule");
      }
      else {
	  newRule = readRule(request);
	  if (newRule == NULL) {
	      result = strdup("Invalid rule");
	  }
	  else {
	      newRuleElem = malloc(sizeof(struct firewallRules_t));
	      newRuleElem->rule = newRule;
	      pthread_rwlock_wrlock (&mut); /* lock exclusive access to rule list */
	      newRuleElem->next = allRules;
	      allRules = newRuleElem;
	      pthread_rwlock_unlock (&mut); /* release the lock */
	      result = strdup("Rule added");
	  }
      }
      return result;
      break;
  case 'C':
      request = skipSpace(request);
      if (request == NULL) {
	  result = strdup("Illegal request");
      }
      else {
	  res = checkConnection (request);
	  if (res == -1) {
	      result = strdup("Illegal IP address or port specified");
	  }
	  else if (res == 1) {
	      result = strdup("Connection accepted");
	  }
	  else {
	      result = strdup("Connection rejected");
	  }
      }
      return result;
      break;
  case 'D':
      request = skipSpace(request);
      if (request == NULL) {
	  result = "Invalid rule";
      }
      else {
	  result = deleteRule(request);
      }
      return strdup(result);
      break;
  case 'L':
      if (!(isWhiteSpace(request+1))) {
	  result = strdup("Illegal request");
      }
      pthread_rwlock_rdlock (&mut); /* lock exclusive access to rule list */
      tmp = allRules;
      result = strdup("");
      while(tmp) {
	  result = printRuleToString(result, tmp->rule);
	  pthread_rwlock_rdlock (&(tmp->rule->connectionLock)); /* lock exclusive access to rule list */
	  temp = tmp->rule->connections;
	  while (temp) {
	      result = printQueryToString(result, temp);
	      temp = temp->next;
	  }
	  pthread_rwlock_unlock (&(tmp->rule->connectionLock)); /* lock exclusive access to rule list */
	  tmp=tmp->next;
      }
      pthread_rwlock_unlock (&mut); /* lock exclusive access to rule list */
      return result;
      break;
  case 'R':
      if (!(isWhiteSpace(request+1))) 
	  result = strdup("Illegal request");
      else {
	  pthread_rwlock_rdlock (&req_mut); /* lock exclusive access to rule list */

	  req = firstRequest;
	  result = strdup("");
	  while(req) {
	      result = realloc(result, strlen(result) + strlen(req->request) + 2);
	      result = strcat (result, req->request);
	      result = strcat(result, "\n");
	      req = req->next;
	  }
	  pthread_rwlock_unlock (&req_mut); /* lock exclusive access to rule list */
      }
      return result;
      break;
  case 'F':
      deleteAllLists();
      return strdup("All rules deleted");
  default:
      result  = strdup("Illegal request");
      return result;
  }
}


