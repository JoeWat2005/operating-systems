#include <linux/module.h>  /* Needed by all modules */
#include <linux/kernel.h>  /* Needed for KERN_ALERT */
#include <linux/netfilter.h> 
#include <linux/netfilter_ipv4.h>
#include <linux/skbuff.h>
#include <linux/compiler.h>
#include <net/tcp.h>
#include <linux/namei.h>
#include <linux/proc_fs.h>
#include <linux/version.h>
#include <linux/sched/mm.h>
#include "firewall.h"


MODULE_AUTHOR ("Eike Ritter <E.Ritter@cs.bham.ac.uk>");
MODULE_DESCRIPTION ("Extensions to the firewall") ;
MODULE_LICENSE("GPL");
#define BUFFERSIZE 4097 // maximal path length plus 1 for null character
#define FILESIZE 256

struct firewallEntries {
    char *filename;
    int port;
    struct firewallEntries *next;
};

DECLARE_RWSEM(list_sem); /* semaphore to protect list access */
DEFINE_SEMAPHORE(devLock,1); /* semaphore to protect device counter */
static int counter = 0;

struct nf_hook_ops *reg;
struct firewallEntries *firewallEntries = NULL;

static struct proc_dir_entry *Our_Proc_File;

// delete all firewall entries 
static void deleteFirewallList (struct firewallEntries *entries) {
  struct firewallEntries *tmp;

    while (entries) {
	tmp = entries->next;
	kfree (entries->filename);
	kfree (entries);
	entries = tmp;
    }
}

// get name of binary starting the connection 
static char *getExecutable (char *binaryFilename, size_t count) {
    struct path path;
    pid_t mod_pid;
    struct dentry *procDentry;
    size_t bufferFree = count;
    
    char cmdlineFile[FILESIZE];
    int res;
    int length;

    mod_pid = current->pid;
    snprintf (cmdlineFile, FILESIZE, "/proc/%d/exe", mod_pid); 
    res = kern_path (cmdlineFile, LOOKUP_FOLLOW, &path);
    if (res) {
	printk (KERN_INFO "Could not get dentry for %s!\n", cmdlineFile);
	return NULL;
    }

    binaryFilename[0] = '\0';

    procDentry = path.dentry;
    length = 0;
    while ((strcmp (procDentry->d_name.name, "/") != 0) && (bufferFree > 0)) {
	const char *entry;

	//	printk (KERN_INFO "The previous length is %d\n", length);
	entry = procDentry->d_name.name;
	//	printk (KERN_INFO "The name is %s\n", entry);
	if (bufferFree < (strlen (entry) + 1)) {
	    kfree (binaryFilename);
	    path_put(&path); //free path again
	    return NULL;
	}
	memmove(binaryFilename + strlen(entry) + 1, binaryFilename, length + 1);
	//	printk (KERN_INFO "The moved string is %s\n", binaryFilename + strlen(entry) + 1);
	binaryFilename[strlen(entry)] = '/';
	memcpy (binaryFilename, entry, strlen (entry));
	bufferFree = bufferFree - strlen(entry) -1;
	procDentry = procDentry->d_parent;
	length = length + strlen (entry) + 1;
	//	printk (KERN_INFO "The partial filename is %s\n", binaryFilename);
    }
    path_put(&path); //free path again

    /* adjust / */
    length = strlen (binaryFilename);
    memmove(binaryFilename + 1, binaryFilename, strlen(binaryFilename));
    binaryFilename[length] = '\0';
    binaryFilename[0] = '/';	   
    
    printk (KERN_INFO "The filename of the executable is %s\n", binaryFilename);
    return binaryFilename;
}

// check list whether connection should be allowed 
static int allowConnection (int port) {
    struct firewallEntries *tmp;
    int res = 1;
    char *buf;
    char *binaryFilename;

    /* get filename */
    buf = kmalloc (BUFFERSIZE, GFP_KERNEL);
    if (!buf) {
           /* should not happen */
	    return 1;
    }
	
    binaryFilename = getExecutable (buf, BUFFERSIZE);
    if (!binaryFilename) {
         printk(KERN_INFO "Couldn't get binary filename!\n");
         kfree (buf);
    }

    tmp = firewallEntries;
    // protect list access via read-semaphore 
    down_read (&list_sem);
    while (tmp) {
	if (port == tmp->port)  {
	  if (!binaryFilename) {
	    up_read(&list_sem);
	    return 0;
	  }
          res = 0;
	  if (strcmp (tmp->filename, binaryFilename) == 0) {
	      up_read (&list_sem);
	      printk (KERN_INFO "Allowing connection to port %d for program %s\n", port, binaryFilename);
	      return 1;
	  }
	}
	tmp = tmp->next;
    }
    up_read (&list_sem);
    if (binaryFilename) {
        kfree(binaryFilename);
    }
    return res;
}

// add entry to firewall list
static struct firewallEntries *add_entry (struct firewallEntries *firewallEntries, int port, char *prog) {
  
    struct firewallEntries *newEntry;
    /* allocate memory for new list element */
    newEntry = kmalloc (sizeof (struct firewallEntries), GFP_KERNEL);
    if (!newEntry) {
	return NULL;
    }

    newEntry->port = port;
    newEntry->filename = prog;
    newEntry->next = firewallEntries;
      
    /* return new list */
    return newEntry;

}


// the firewall hook - called for each outgoing packet 
#if LINUX_VERSION_CODE <= KERNEL_VERSION(4, 3, 0)
#error "Kernel version < 4.4 not supported!"
//kernels < 4.4 need another firewallhook!
#endif
static unsigned int FirewallExtensionHook(
  void* priv,
  struct sk_buff *skb,
  const struct nf_hook_state *state){
    struct tcphdr *tcp;
    struct mm_struct *mm;
    struct sock *sk;
    struct iphdr *ip;
    struct ipv6hdr *ip6;
	
  sk = skb->sk;
  if (!sk) {
    printk (KERN_INFO "firewall: netfilter called with empty socket!\n");;
    return NF_ACCEPT;
  }
  if (sk->sk_family == AF_INET6) {
      ip6 = ipv6_hdr(skb);
      if (!ip6) {
	  printk (KERN_INFO "firewall: Cannot get IPv6 header!\n!");
      return NF_ACCEPT;
      }
      if (ip6->nexthdr != IPPROTO_TCP) {
	  printk(KERN_INFO "IPv6 non TCP-packet found\n");
	  return NF_ACCEPT;
      }
  }
  else if (sk->sk_family == AF_INET) {
      ip = ip_hdr (skb);
      if (!ip) {
	  printk (KERN_INFO "firewall: Cannot get IP header!\n!");
	  return NF_ACCEPT;
      }
      if (ip->protocol != IPPROTO_TCP) {
	  printk (KERN_INFO "firewall: netfilter called with non-TCP-packet with number %d.\n", ip->protocol);
	  return NF_ACCEPT;
      }
  }
  else {
      printk (KERN_INFO "Non AF_INET packet found\n");
      return NF_ACCEPT;

  }
  
    /* get the tcp-header for the packet */
  tcp = tcp_hdr(skb);
    if (!tcp) {
	printk (KERN_INFO "Could not get tcp-header!\n");
	return NF_ACCEPT;
    }
    if (tcp->syn) {
	printk (KERN_INFO "firewall: Starting connection \n");
	if (sk->sk_family == AF_INET6) {
	    printk(KERN_INFO "firewall: Destination address = %pI6\n", &(ip6->daddr));
	}
	else {
	    printk(KERN_INFO "firewall: Destination address = %pI4 \n", &(ip->daddr));
	}
	printk (KERN_INFO "firewall: destination port = %d\n", htons(tcp->dest)); 
		
	if (in_irq() || in_softirq() || !(mm = get_task_mm(current))) {
		printk (KERN_INFO "Not in user context - retry packet\n");
		return NF_ACCEPT;
	}
	mmput (mm);

	if (!(allowConnection (htons(tcp->dest)))) {
	    tcp_done (sk); /* terminate connection immediately */
	    return NF_DROP;
	}
    }
    return NF_ACCEPT;	
}

// extract the program name from the input submittedd via proc - file
// allocates memory for result 
static char *extractString (char *buf, size_t size) {
    int count = 0;
    char * res;

    while ((size > 0) && (buf[count] !=  '\0')) {
	count++;
	size--;
    }
    
    if (size == 0) {
	return NULL;
    }

    res = kmalloc (count+1, GFP_KERNEL);
    if (!res) 
	return NULL;
    memcpy (res, buf, count+1);
    return res;
}
    
// display firewall table 
static void show_table (struct firewallEntries *firewallEntries) {

  struct firewallEntries *tmp;
  down_read (&list_sem); /* lock for reading */
  tmp = firewallEntries;
  while (tmp) {
      printk (KERN_INFO "Firewall rule: %d %s\n", tmp->port, tmp->filename);
      tmp = tmp->next;
  }
  up_read (&list_sem); /* unlock reading */

}


// called when proc-file is written by user space program 
static ssize_t kernelWrite (struct file *file, const char __user *buffer, size_t count, loff_t *offset) {


  char *kernelBuffer; /* the kernel buffer */
  int size;
  
  struct firewallEntries *tmp = NULL;
  struct firewallEntries *old;
  int port;
  char *pos;
  char *prog;

  //  printk (KERN_INFO "kernelWrite entered\n");

  kernelBuffer = kmalloc (count, GFP_KERNEL); /* allocate memory */
   
  if (!kernelBuffer) {
    return -ENOMEM;
  }


  /* copy data from user space */
  if (copy_from_user (kernelBuffer, buffer, count)) { 
    kfree (kernelBuffer);
    return -EFAULT;
  }
      

  size = count -1;
  pos = kernelBuffer + 1;
  switch (kernelBuffer[0]) {
    case ADD_ENTRY:
	while (size >= sizeof (int)) {
	    memcpy (&port, pos,  sizeof (int));
	    printk (KERN_INFO "Read port %d\n", port);
	    if (port == -1) {
		kfree (kernelBuffer);
		/* now change over the rules */
		down_write(&list_sem);
		old = firewallEntries;
		firewallEntries = tmp;
		up_write(&list_sem);
		deleteFirewallList(old);
		return count;
	    }
	    size = size - sizeof (int);
	    pos = pos + sizeof (int);
	    prog = extractString (pos, size);
	    printk (KERN_INFO "Read string %s\n", prog);
	    if (!prog) {
		kfree (kernelBuffer);
		deleteFirewallList(tmp);
		return -EFAULT;
	    }
	    old = tmp;
	    tmp = add_entry (tmp, port, prog);
	    if (!tmp) {
		kfree (prog);
		kfree (kernelBuffer);
		deleteFirewallList(old);
		return -EFAULT;
	    }
	    size = size - strlen (prog) -1;
	    pos = pos + strlen (prog) + 1;
	}
	printk (KERN_INFO "Illegal entry detected, aborting!\n");
	kfree(kernelBuffer);
	deleteFirewallList(tmp);
	return -EFAULT;
  case SHOW_TABLE:
      show_table (firewallEntries);
      break;
    default: 
      printk (KERN_INFO "kernelWrite: Illegal command \n");
  }
  kfree (kernelBuffer);
  return count;
}
  


/* 
 * The file is opened - check exclusivity 
 */
static int procfs_open(struct inode *inode, struct file *file)
{
  int res = 0;
  
  down(&devLock);
  if (counter) {
    res = -EAGAIN;
  }
  else {
    counter++;
  }
  up(&devLock);
  return res;
}
/* 
 * The file is closed - decrease reference count 
 */
static int procfs_close(struct inode *inode, struct file *file)
{
  down(&devLock);
  counter--;
  up(&devLock);
  return 0;
}

const struct proc_ops File_Ops_4_Our_Proc_File = {
    .proc_write  = kernelWrite,
    .proc_open 	 = procfs_open,
    .proc_release = procfs_close,
};



static struct nf_hook_ops firewallExtension_ops = {
	.hook    = FirewallExtensionHook,
	.pf      = NFPROTO_INET,
	.priority = NF_IP_PRI_FIRST,
	.hooknum = NF_INET_LOCAL_OUT
};

int init_module(void)
{

  int errno;


  /* create the /proc file */
  Our_Proc_File = proc_create_data(PROC_ENTRY_FILENAME, 0644, NULL, &File_Ops_4_Our_Proc_File, NULL);
    
  /* check if the /proc file was created successfuly */
  if (Our_Proc_File == NULL){
      printk(KERN_ALERT "Error: Could not initialize /proc/%s\n",
	     PROC_ENTRY_FILENAME);
      return -ENOMEM;
  }
    
  printk(KERN_INFO "/proc/%s created\n", PROC_ENTRY_FILENAME);
    

  errno = nf_register_net_hook (&init_net, &firewallExtension_ops); /* register the hook */
  if (errno) {
      remove_proc_entry(PROC_ENTRY_FILENAME, NULL);
      printk (KERN_INFO "Firewall extension could not be registered!\n");
  } 
  else {
      printk(KERN_INFO "Firewall extensions module loaded\n");
  }
  

  // A non 0 return means init_module failed; module can't be loaded.
  return errno;
}


void cleanup_module(void)
{


    remove_proc_entry(PROC_ENTRY_FILENAME, NULL);
    printk(KERN_INFO "/proc/%s removed\n", PROC_ENTRY_FILENAME);  
    nf_unregister_net_hook (&init_net, &firewallExtension_ops); /* restore everything to normal */

    deleteFirewallList(firewallEntries);
    printk(KERN_INFO "Firewall extensions module unloaded\n");
}  
