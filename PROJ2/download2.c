#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <netdb.h>
#include <libgen.h>

#define FTP_PORT 21
#define BUFFER_SIZE 1024

typedef struct {
    char user[128];
    char password[128];
    char host[256];
    char path[512];
} FTP_URL;

int parse_url(const char *url, FTP_URL *ftp_url) {
    char temp_url[1024];
    char *at_pos, *slash_pos, *colon_pos;
    char *host_start;

    if (strncmp(url, "ftp://", 6) != 0) {
        fprintf(stderr, "Error: URL must start with ftp://\n");
        return -1;
    }

    strcpy(temp_url, url + 6);

    // Default credentials for anonymous login
    strcpy(ftp_url->user, "anonymous");
    strcpy(ftp_url->password, "anonymous@");

    // Find @ to separate credentials from host
    at_pos = strchr(temp_url, '@');

    if (at_pos != NULL) {
        // Credentials present
        *at_pos = '\0';
        host_start = at_pos + 1;

        // Parse user:password
        colon_pos = strchr(temp_url, ':');
        if (colon_pos != NULL) {
            *colon_pos = '\0';
            strcpy(ftp_url->user, temp_url);
            strcpy(ftp_url->password, colon_pos + 1);
        } else {
            // Only username provided
            strcpy(ftp_url->user, temp_url);
        }
    } else {
        // No credentials, host starts at beginning
        host_start = temp_url;
    }

    // Parse host and path
    slash_pos = strchr(host_start, '/');
    if (slash_pos != NULL) {
        *slash_pos = '\0';
        strcpy(ftp_url->host, host_start);
        strcpy(ftp_url->path, slash_pos + 1);
    } else {
        // No path specified
        strcpy(ftp_url->host, host_start);
        strcpy(ftp_url->path, "");
    }

    return 0;

}

int read_response(int sockfd, char *buffer, size_t size) {
    int bytes_read = 0;
    memset(buffer, 0, size);

    while (1) {
        int n = read(sockfd, buffer + bytes_read, size - bytes_read - 1);
        if (n <= 0) break;
        bytes_read += n;

        // Acaba em CLRF
        if (bytes_read >= 2 && buffer[bytes_read-2] == '\r' && buffer[bytes_read-1] == '\n') {
            if (bytes_read < 4 || buffer[3] == ' ') {
                break;
            }
        }
    }

    printf("< %s", buffer);
    return bytes_read;
}


int send_command(int sockfd, const char *cmd, const char *arg) {
    char buffer[BUFFER_SIZE];

    if (arg != NULL) {
        snprintf(buffer, sizeof(buffer), "%s %s\r\n", cmd, arg);
    } else {
        snprintf(buffer, sizeof(buffer), "%s\r\n", cmd);
    }

    printf("> %s", buffer);

    if (write(sockfd, buffer, strlen(buffer)) < 0) {
        perror("write()");
        return -1;
    }

    return 0;
}


int parse_pasv_response(const char *response, char *ip, int *port) {

    // resposta tipo (192, 80, 100, 12, 352, 424)
    char *start = strchr(response, '(');
    if (start == NULL) return -1;

    int ip1, ip2, ip3, ip4, p1, p2;
    if (sscanf(start, "(%d,%d,%d,%d,%d,%d)", &ip1, &ip2, &ip3, &ip4, &p1, &p2) != 6) {
        return -1;
    }

    sprintf(ip, "%d.%d.%d.%d", ip1, ip2, ip3, ip4);
    *port = p1 * 256 + p2;

    return 0;
}

int connect_to_server(const char *host, int port) {
    int sockfd;
    struct sockaddr_in server_addr;
    struct hostent *h;

    if ((h = gethostbyname(host)) == NULL) {
        herror("gethostbyname()");
        return -1;
    }

    printf("Connecting to %s [%s]:%d\n", host, inet_ntoa(*((struct in_addr *) h->h_addr)), port);

    //  Isto e do clientTCP, tou so a confiar
    bzero((char *) &server_addr, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr = *((struct in_addr *) h->h_addr);
    server_addr.sin_port = htons(port);

    /*open a TCP socket*/
    if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("socket()");
        return -1;
    }

    /*connect to server*/
    if (connect(sockfd, (struct sockaddr *) &server_addr, sizeof(server_addr)) < 0) {
        perror("connect()");
        close(sockfd);
        return -1;
    }

    return sockfd;
}

int ftp_download(const char *url) {
    FTP_URL ftp_url;
    char buffer[BUFFER_SIZE];
    int control_sockfd, data_sockfd;
    char data_ip[16];
    int data_port;
    FILE *file;
    char *filename;
    char path_copy[512];
    int bytes_read;

    printf("URL: %s\n\n", url);

    if (parse_url(url, &ftp_url) < 0) {
        fprintf(stderr, "Failed to parse URL\n");
        return -1;
    }

    printf("Host: %s\n", ftp_url.host);
    printf("User: %s\n", ftp_url.user);
    printf("Path: %s\n\n", ftp_url.path);

    control_sockfd = connect_to_server(ftp_url.host, FTP_PORT);
    if (control_sockfd < 0) {
        fprintf(stderr, "Failed to connect to server\n");
        return -1;
    }

    // Read welcome message
    read_response(control_sockfd, buffer, sizeof(buffer));
    if (atoi(buffer) != 220) {
        fprintf(stderr, "Unexpected welcome response\n");
        close(control_sockfd);
        return -1;
    }

    // Send USER command
    send_command(control_sockfd, "USER", ftp_url.user);
    read_response(control_sockfd, buffer, sizeof(buffer));
    int code = atoi(buffer);

    // Send PASS command if required
    if (code == 331) {
        send_command(control_sockfd, "PASS", ftp_url.password);
        read_response(control_sockfd, buffer, sizeof(buffer));
        code = atoi(buffer);
    }

    if (code != 230) {
        fprintf(stderr, "Login failed\n");
        close(control_sockfd);
        return -1;
    }

    printf("\nLogin successful!\n\n");

    // **FIX 1: Set binary mode**
    send_command(control_sockfd, "TYPE", "I");
    read_response(control_sockfd, buffer, sizeof(buffer));
    if (atoi(buffer) != 200) {
        fprintf(stderr, "Failed to set binary mode\n");
        close(control_sockfd);
        return -1;
    }

    // Enter passive mode
    send_command(control_sockfd, "PASV", NULL);
    read_response(control_sockfd, buffer, sizeof(buffer));
    if (atoi(buffer) != 227) {
        fprintf(stderr, "PASV command failed\n");
        close(control_sockfd);
        return -1;
    }

    // Parse PASV response
    if (parse_pasv_response(buffer, data_ip, &data_port) < 0) {
        fprintf(stderr, "Failed to parse PASV response\n");
        close(control_sockfd);
        return -1;
    }

    printf("Data connection: %s:%d\n\n", data_ip, data_port);

    // **FIX 2: Send RETR command BEFORE connecting to data port**
    send_command(control_sockfd, "RETR", ftp_url.path);
    read_response(control_sockfd, buffer, sizeof(buffer));
    code = atoi(buffer);

    if (code != 150 && code != 125) {
        fprintf(stderr, "RETR command failed (file may not exist)\n");
        close(control_sockfd);
        return -1;
    }

    // **FIX 3: NOW connect to data port**
    data_sockfd = connect_to_server(data_ip, data_port);
    if (data_sockfd < 0) {
        fprintf(stderr, "Failed to connect to data port\n");
        close(control_sockfd);
        return -1;
    }

    // **FIX 4: Make a copy before calling basename**
    strcpy(path_copy, ftp_url.path);
    filename = basename(path_copy);

    // Open local file for writing
    file = fopen(filename, "wb");
    if (file == NULL) {
        perror("fopen()");
        close(data_sockfd);
        close(control_sockfd);
        return -1;
    }

    printf("Downloading to: %s\n", filename);

    // Download file
    int total_bytes = 0;
    while ((bytes_read = read(data_sockfd, buffer, sizeof(buffer))) > 0) {
        fwrite(buffer, 1, bytes_read, file);
        total_bytes += bytes_read;
        printf(".");
        fflush(stdout);
    }

    printf("\n\nDownloaded %d bytes\n", total_bytes);

    fclose(file);
    close(data_sockfd);

    // Read transfer complete message
    read_response(control_sockfd, buffer, sizeof(buffer));

    // Send QUIT command
    send_command(control_sockfd, "QUIT", NULL);
    read_response(control_sockfd, buffer, sizeof(buffer));

    close(control_sockfd);

    printf("\n=== Download completed successfully! ===\n");

    return 0;
}


int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s ftp://[<user>:<password>@]<host>/<url-path>\n", argv[0]);
        exit(-1);
    }

    if (ftp_download(argv[1]) < 0) {
        fprintf(stderr, "\nDownload failed\n");
        exit(-1);
    }

    return 0;
}




