#define _GNU_SOURCE
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>
#include <ctype.h>
#include "firewall.h"


int checkFilename (char *filename) {
    struct stat statBuf;


    if (stat (filename, &statBuf) == -1) {
	printf ("stat failed for file %s\n", filename);
	return -EINVAL;
    }
    
    if (!(statBuf.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH))) {
	printf ("Cannot execute file %s\n", filename);
	return -EPERM; 
	
    }
    return 0;
}

char *getProgName (char *line, int* port) {

    char *pos, *beg, *end, *res;

    *port = 0;

    /* find beginning of string */
    
    //    printf ("Now parsing line %s\n", line);
    pos = line;
    while (isdigit(*pos)) {
      *port = 10 * (*port) + (*pos - '0');
	if (*port > 70000) {
	  return NULL;
	}
	pos++;
    }
    if (*pos == ' ') {
       pos++;
    }
    else {
      return NULL;
    }
    
    beg = pos;
    //    printf ("Have parsed %ld characters\n", beg -line);
    while ((*pos != '\0') && (*pos != '\n')) {
	pos++;
    }
    if (pos == beg) {
	return NULL;
    }
    end = pos;
    //    printf ("Now copying string %s\n", beg);
    //    printf ("Have string of length %ld\n", end -beg);
    res = malloc (end-beg+1);
    if (!res) {
	fprintf (stderr, "Memory allocation failed, exiting!\n");
	exit (1);
    }
    memcpy (res, beg, end-beg);
    res[end-beg] = '\0';
    //    printf ("Parsed string %s\n", res);
    return res;
}

// add line to the temporary buffer, extending it if necessary 
char *addEntry (char *firewallEntries, int port, char *filename, int *size) {
    
    firewallEntries = realloc (firewallEntries, *size + sizeof(int) + strlen (filename) +1);
    memcpy (firewallEntries + *size, &port, sizeof (int));
    strcpy (firewallEntries + *size + sizeof (int), filename);
    *size = *size + sizeof (int) + strlen (filename) +1;
    return firewallEntries;
}

    

int main (int argc, char **argv) {
  
  FILE *inputFile;
  int procFileFd;
  size_t len;
  char *line = NULL;
  char *firewallEntries = NULL;
  int size;
  char *filename;
  int end;
  char *procFilename;
  char command;
  int port;

  procFilename = malloc (sizeof (PROC_ENTRY_FILENAME) + 7);
  if (!procFilename) {
      fprintf (stderr, "Cannot allocate memory, exiting!\n");
      exit (1);
  }
  strcpy (procFilename, "/proc/");
  strcat (procFilename, PROC_ENTRY_FILENAME);
  procFileFd = open (procFilename, O_WRONLY); /* open the proc-file for writing */
  
  if (procFileFd == -1) {
    fprintf (stderr, "Opening failed!\n");
    exit (1);
  }

  if ((argc == 2) && (strcmp (argv[1], "L") == 0)) {
      command = 'L';
      if (write (procFileFd, &command, 1) != 1) {
	  fprintf(stderr, "Writing command failed!\n");
	  exit (1);
      }
      close (procFileFd);
      exit (0);
  }

  if ((argc != 3) || (strcmp (argv[1], "W") != 0)) {
      fprintf (stderr, "Usage: %s L or %s W <file>\n", argv[0], argv[0]);
    exit (1);
  }
      
  inputFile = fopen (argv[2], "r"); /* open the input file for reading */
  if (!inputFile) {
      fprintf (stderr, "Opening %s failed!\n", argv[2]);
    exit (1);
  }
      
  firewallEntries = malloc (1);
  firewallEntries[0] = 'W';
  size = 1;
  while (getline (&line, &len, inputFile) != -1) {
    filename = getProgName (line, &port);
      if (!filename || port > 65535) {
	  fprintf (stderr, "ERROR: Ill-formed file!\n");
	  exit (1);
      }
      if (checkFilename (filename)) {
	  fprintf (stderr, "ERROR: Cannot execute file!\n");
	  exit (1);
      }
      else {
	  firewallEntries = addEntry (firewallEntries, port, filename, &size);
      }
      free (line);
      line = NULL;
  }
  firewallEntries = realloc (firewallEntries, size + sizeof (int));
  end = -1;
  memcpy (firewallEntries + size, &end, sizeof (int));
  size = size + sizeof (int);
  /* Check return status of write */
  if (write (procFileFd, firewallEntries, size) != size) {
      fprintf(stderr, "Writing rules failed!\n");
      exit(1);
  }

  close (procFileFd); /* make sure data is properly written */
  fclose (inputFile);
  
  exit (0);

}
  

