#include "types.h"
#include "stat.h"
#include "user.h"
#include "fcntl.h"

#define FILENAME "testfile.txt"

int
main(int argc, char *argv[])
{
    char buf[100];
    int fd;

    // Get initial read count
    int initial = getreadcount();
    printf("Initial read count: %d\n", initial);

    // Open file and read 100 bytes
    fd = open(FILENAME, O_RDONLY);
    if(fd < 0){
        printf("Cannot open file %s\n", FILENAME);
        exit(1);
    }

    int n = read(fd, buf, 100);
    if(n < 0){
        printf("Read failed\n");
        close(fd);
        exit(1);
    }
    close(fd);

    // Get read count after reading
    int after = getreadcount();
    printf("Read count after reading 100 bytes: %d\n", after);

    printf("Bytes read by read() in this operation: %d\n", after - initial);

    exit(0);
}
