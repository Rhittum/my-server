#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

void error (char *msg) {
	perror(msg);

	exit(1);
}

void assign(char *buf, char *var, int ptr, int tempptr) {
	int j=0;
	for (int i=ptr; i<tempptr; i++, j++) {
		var[j] = buf[i];
	}
	var[j] = '\0';
}

int main(int argc, char *argv[]) {
	int sock, port, clilen, n, httpStatusCode, ptr=0, tempptr=0;
	struct sockaddr_in6 serv_addr, cli_addr;
	char header[256], body[128];
	char *buffer, *method, *path, *version, *httpStatusResponse;

	port = atoi(argv[1]);
	sock = socket(AF_INET6, SOCK_STREAM, 0);

	bzero((char *) &serv_addr, sizeof(serv_addr));

	serv_addr.sin6_family = AF_INET6;
	serv_addr.sin6_port = htons(port);
	serv_addr.sin6_addr = in6addr_any;

	if (bind(sock, (struct sockaddr *) &serv_addr, sizeof(serv_addr)) < 0) error("Error on binding.");

	listen(sock, 5);

	while (1) {
		clilen = sizeof(cli_addr);
		int newsock = accept(sock, (struct sockaddr *) &cli_addr, &clilen);

		buffer = malloc(256*sizeof(char));
		bzero(buffer, 256);
		n = read(newsock, buffer, 255);
		if (n<0) error("Error reading from socket.");

		// For handling IPv4 request line
		for (int i=0; i<3; i++) {
			do tempptr++;
			while (buffer[tempptr]!='\r' && buffer[tempptr]!=' ');

			switch (i) {
				case 0: method = malloc(((tempptr-ptr)+1)*sizeof(char));
					assign(buffer, method, ptr, tempptr);
					break;
				case 1: path = malloc(((tempptr-ptr)+1)*sizeof(char));
					assign(buffer, path, ptr, tempptr);
					break;
				case 2: version = malloc(((tempptr-ptr)+1)*sizeof(char));
					assign(buffer, version, ptr, tempptr);
					break;
				default: printf("Some obscure error occurred.");
			}
			ptr = ++tempptr;
		}

		if (strcmp(method, "GET")==0) {
			if (strcmp(path, "/")==0) httpStatusCode = 200;
			else httpStatusCode = 404;
		} else httpStatusCode = 501;

		switch (httpStatusCode) {
			case 200: httpStatusResponse = "200 OK";
				  sprintf(body, "<h1>Hi from the server!</h1>");
				  break;
			case 404: httpStatusResponse = "404 NOT FOUND";
				  sprintf(body, "<h1>%s path doesn't exist.</h1>", path);
				  break;
			case 501: httpStatusResponse = "501 NOT IMPLEMENTED";
				  sprintf(body, "<h1>%s method isn't implemented yet.</h1>", method);
				  break;
			default: printf("System error!");
		}
		sprintf(header, 
				"HTTP/1.1 %s\r\n"
				"Content-Type: text/html\r\n"
				"Content-Length: %ld\r\n"
				"\r\n",
				httpStatusResponse, strlen(body) 
		       );
		printf("\n%s\n",buffer);
		printf("%s\n",header);
		printf("%s\n",body);
			   
		free(buffer);
		free(method);
		free(path);
		free(version);

		n = write(newsock, header, strlen(header));
		if (n<0) error("Error on writing to socket.");
		write(newsock, body, strlen(body));

		close(newsock);
		ptr = tempptr = 0;
	}

	close(sock);

	return EXIT_SUCCESS;
}
