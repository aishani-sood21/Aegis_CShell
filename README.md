
 #### Aegis 🛡️: A Custom Unix Shell in C
### About Aegis
Aegis is a custom-built command-line shell designed to provide a secure and powerful interface for interacting with the operating system. Named after the mythical shield of Zeus, Aegis reflects its role as a protective and commanding force, executing user commands with a focus on reliability and control. This project serves as a hands-on learning experience for understanding core OS concepts like process management, I/O redirection, and inter-process communication.


## How to run?
To compile and run this shell, you need:

GCC: The GNU Compiler Collection to compile the C files.
Make: The build automation tool to simplify the build process.
Unix/Linux Environment: The shell is designed to run in a Unix-like environment.

# 1.Clone the repository

cd shell


# 2.Compile the shell

Use

''' make all'''


# 3. To Run
'''./shell.out'''


## Files

All .c files are in src subdirectory and .h header files are in include subdirectory

### Core Files
- **main.c** – Entry point for the shell; initializes and starts the main loop.  
 
- **setup.c** – Performs initial setup and environment configuration for the shell.  
- **prompt.c** – Displays and manages the interactive shell prompt.  

### Command Execution
- **execute.c** – Handles launching and executing external programs/commands.  
- **parse.c** – Parses command strings into tokens and structured commands.  
- **pipeline.c** – Implements pipelines (`|`) for connecting multiple commands.  
- **shell_exec.c** – Contains core shell execution logic for built-in commands.  

### Built-in Commands
- **hop.c** – Implements the built-in `hop` command to change directories.  
- **reveal.c** – Implements the built-in `reveal` command to show directory contents, with support for `-l` and `-a` 
flags.  
- **jobs.c** – Manages background and foreground jobs, including job control('activities' & 'ping' commands).  
 **log.c** – Implements 'log' command for debugging and tracking shell activity.  

### Utilities
- **signal.c** – Sets up and handles signal management (e.g., `Ctrl+C`, `Ctrl+Z`).  

- **input.c** – Reads and preprocesses user input from the shell prompt.  




### Supported Commands

## 1. hop
The hop command allows a user to change the shell’s current working directory.

# Supported Flags
. Retains the current directory..

.. Moves to the parent directory of the current directory.

~ Changes the directory to the user's home directory.

- Switches to the last visited directory.

 </path> Changes the directory to the specified path


 ## 2. reveal
 The reveal command allows a user to view the files and directories in a directory.

 # Supported Flags
 1. -a: When this flag is set, reveal all files and directories, including hidden ones. The default behavior is to not reveal hidden files and directories.
 2. -l: When this flag is set, reveal files and directories in a line by line format, i.e. only one entry per line.


 ## 3. log
 The log command allows a user to view their recently executed commands.
 # Supported Functionalities
 The command exhibits three behaviors:
 No arguments: Print the stored commands in order of oldest to newest.
 purge: Clear the history.
 execute <index>: Execute the command at the given index (one-indexed, indexed in order of newest to oldest). Do not store the executed command.



## 4. activities
The activities command lists all processes spawned by the shell that are still running or stopped.


## 5. ping
The ping command sends a signal to a process with the specified PID.


# Besides these above commands, Aegis can also support STANDARD COMMANDS like echo, cat, ls, sleep etc.



### Assumptions

1. The max length of shell input is 1024 characters
2. The max no of arguments that this shell Aegis can handle is 64
3. Log file will store a maximum of 15 commands at a time
4. Just like ordinary bash,any whitespaces,tabs etc. or invalid characters between flags will give errors.Be careful while giving inputs

5. Background processes are initiated by putting '&' at the end of each command,
6. For some processes, linux does not let us obtain paths to their executables due to permission issues,such paths are not being printed

7. Stick to the flags mentioned in this README file for custom executed commands otherwise you will get an error
8. To run the ***networking part** we have to run the make file in networking directory of cloned directory
9. Simillarly as point 8 for Xv6
10. If two pipes are placed simulataneously without any non-empty string in between,then error would be printed
11. Any command which does not follow the parsing rules will result in an error "Invalid Syntax"
12. Any command which does not has any implementation associated with it, custom or standard will give error: Command_name: "Command Not Found!"
13. I have tried background processes mainly with ***Sleep*** command, be careful before using with any other command
14. For ***ping*** command if proccess does not exist it will print on terminal: "No such process found!"
15. Due to double forking there may be instances when command is being printed twice,please ignore this
16. In ***sequential execution***, if a command fails to execute, the shell continues executing the subsequent commands.
17. Also in ***sequential execution***, shell executes the commands in the order in which they appeared.
18. For >, the shell creates a new file (wipes it if it already exists) and opens it for writing.
19. For >>, the shell appends to the passed file (or creates if it doesn’t exist) and opens it for appending.
20. When multiple output redirections are present (e.g., command > file1 > file2), only the last one takes effect.



### Acknowlegments
I would like to acknowledge the use of OpenAI's ChatGPT-4 , Google Gemini, Claude AI, Linux Manpages and Man7.org for creating this shell and debugging any errors







