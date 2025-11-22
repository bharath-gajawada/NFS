# Network File System (NFS)

A distributed Network File System implementation featuring a centralized naming server, multiple storage servers, and client support for concurrent file operations with access control.

## Overview

This NFS implementation provides a robust distributed file system where:
- A **Name Server** acts as the central coordinator managing file metadata and routing requests
- Multiple **Storage Servers** handle actual file storage and retrieval
- **Clients** can perform various file operations with proper access control
- Support for concurrent access with file locking mechanisms
- User-based access control with read/write permissions

## Architecture

### Components

1. **Name Server (naming_server.c)**
   - Central coordination point for the entire system
   - Maintains file metadata and storage server information
   - Handles client authentication and access control
   - Routes file operation requests to appropriate storage servers
   - Runs on port 5555

2. **Storage Server (storage_server.c)**
   - Manages physical file storage and retrieval
   - Handles direct client connections for read/write/stream operations
   - Processes file creation and deletion requests from Name Server
   - Each server has unique ID and port assignments
   - Supports dynamic registration with Name Server

3. **Client (client.c)**
   - Interactive command-line interface for users
   - Authenticates with username
   - Performs file operations through Name Server
   - Establishes direct connections with Storage Servers for data transfer

## Features

### User Operations

- **VIEW** - List files (with `-a` for all files, `-l` for detailed listing)
- **READ** - Read complete file contents
- **CREATE** - Create new files
- **WRITE** - Update file content at word level with sentence locking
- **DELETE** - Remove files (owner only)
- **INFO** - Display file metadata (size, owner, timestamps, word/char count)
- **STREAM** - Stream file content word-by-word with 0.1s delay
- **LIST** - Show all registered users
- **ADDACCESS** - Grant read (-R) or write (-W) access to users (owner only)
- **REMACCESS** - Revoke user access (owner only)

### System Features

- **Access Control**: Owner-based permissions with granular read/write access
- **Concurrent Access**: Multiple clients can access files simultaneously
- **File Locking**: Sentence-level locks during write operations
- **Data Persistence**: Files persist across server restarts
- **Error Handling**: Comprehensive error codes and messages
- **Logging**: Timestamped logs for all operations

## Setup and Installation

### Prerequisites

- Linux/Unix operating system (required for POSIX sockets and threading)
- GCC compiler
- POSIX threads support (pthread)
- Network utilities

**Note**: This implementation uses POSIX sockets and is designed for Linux/Unix systems. It will not compile or run on Windows without modifications or using WSL (Windows Subsystem for Linux).

### Building the System

**On Linux/Unix:**

```bash
# Compile all components
make

# Or compile individually
make naming_server
make storage_server
make client
```

**On Windows (using WSL):**

```bash
# First, ensure you're in WSL environment
wsl

# Then compile
make
```

**Manual compilation (if make is not available):**

```bash
gcc -Wall -pthread -g -o naming_server naming_server.c
gcc -Wall -pthread -g -o storage_server storage_server.c
gcc -Wall -pthread -g -o client client.c
```

### Clean Build

```bash
make clean
# Or manually: rm -f naming_server storage_server client
```

## Running the System

### 1. Start Name Server

```bash
./naming_server
```

The Name Server will start on port 5555 and wait for Storage Server and Client connections.

### 2. Start Storage Servers

Open separate terminals and start multiple storage servers:

```bash
# Storage Server 0
./storage_server 0 6100 7100

# Storage Server 1
./storage_server 1 6101 7101

# Storage Server 2
./storage_server 2 6102 7102
```

Parameters: `<server_id> <nm_port> <client_port>`
- `server_id`: Unique identifier (0, 1, 2, ...)
- `nm_port`: Port for Name Server communication
- `client_port`: Port for direct client connections

### 3. Start Clients

Open separate terminals for each client:

```bash
./client
```

Enter username when prompted. Each client gets an interactive shell.

## Usage Examples

### Basic Operations

```bash
# Create a file
alice> CREATE myfile.txt

# Write content
alice> WRITE myfile.txt
Enter sentence number: 1
Enter word updates (word_index content), type 'ETIRW' to finish:
0 Hello
1 world
2 from
3 Alice
ETIRW

# Read file
bob> READ myfile.txt

# View all accessible files
alice> VIEW

# View all files with details
alice> VIEW -al

# Get file information
alice> INFO myfile.txt

# Stream file content
bob> STREAM myfile.txt
```

### Access Control

```bash
# Grant read access
alice> ADDACCESS -R myfile.txt bob

# Grant write access
alice> ADDACCESS -W myfile.txt charlie

# Remove access
alice> REMACCESS myfile.txt bob

# List all users
alice> LIST
```

### File Management

```bash
# Delete file (owner only)
alice> DELETE myfile.txt

# View help
alice> help

# Exit
alice> exit
```

## Port Configuration

| Component | Port Range | Purpose |
|-----------|------------|---------|
| Name Server | 5555 | Client connections |
| Name Server | 6000-6019 | Storage Server registration |
| Storage Servers | 6100+ | Name Server communication |
| Storage Servers | 7100+ | Client data transfer |

## Error Codes

- `0` - Success
- `1` - File not found
- `2` - Access denied
- `3` - File already exists
- `4` - Storage server unavailable
- `5` - Invalid operation
- `6` - File locked

## File Storage

Each storage server creates its own directory:
- `storage0/` - Storage Server 0 files
- `storage1/` - Storage Server 1 files
- `storage2/` - Storage Server 2 files

## Implementation Details

### Access Control
- Files are owned by their creator
- Owner has full read/write access
- Owner can grant/revoke access to other users
- Access control list maintained by Name Server

### Concurrent Operations
- Multiple clients can read simultaneously
- Sentence-level locking for write operations
- Thread-safe data structures with mutex locks

### Data Persistence
- Files stored in storage server directories
- Metadata maintained by Name Server in memory
- Survives storage server restarts

## Limitations

- Name Server failure requires full system restart
- Maximum 20 storage servers supported
- Maximum 100 concurrent clients
- Files limited to text content
- No directory hierarchy support in current version

## Troubleshooting

**Connection refused errors:**
- Ensure Name Server is running before starting Storage Servers
- Check port availability (no conflicts)

**File not found:**
- Verify file was created successfully
- Check access permissions

**Access denied:**
- Confirm user has appropriate permissions
- Only owner can delete files or modify access

## Development

### Project Structure

```
NFS/
├── common.h           # Shared definitions and structures
├── naming_server.c    # Name Server implementation
├── storage_server.c   # Storage Server implementation
├── client.c           # Client implementation
├── Makefile          # Build configuration
└── README.md         # This file
```

### Key Data Structures

- `Packet` - Communication message format
- `FileMeta` - File metadata (owner, size, timestamps)
- `Access` - Access control entries
- `SSInfo` - Storage server information
- `ClientInfo` - Connected client information

## License

This project is for educational purposes.

### `clients.c`
The `clients.c` file implements the functionalities of clients in the NFS system. Key functions include:
- `Print`: Prints the files array.
- The `main` function establishes a connection with the naming server, sends client requests, and communicates with storage servers based on the operation.

### `functions.c`
The `functions.c` file contains common functions used in the NFS implementation. Key functions include:
- `Establish_Connection_as_Server`: Establishes a connection as a server.
- `Accept_Connection`: Accepts a connection.
- `Establish_Connection_as_Client`: Establishes a connection as a client.

