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
	char header[256], body[256];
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

		ptr = 0;
		tempptr = -1;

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
			if (strcmp(path, "/")==0) {
				httpStatusResponse = "200 OK";
				snprintf(body, sizeof(body), "<h1>Hi from the server!</h1><br><br><h1>Good Morning!!!!</h1><br><img src=\"/cat-tongue.jpg\" height=\"400\" width=\"600\" loading=\"lazy\">");

				snprintf(header, sizeof(header), 
						"HTTP/1.1 %s\r\n"
						"Content-Type: text/html\r\n"
						"Content-Length: %ld\r\n"
						"\r\n",
						httpStatusResponse, strlen(body) 
				       );

				n = write(newsock, header, strlen(header));
				if (n<0) error("Error on writing to socket.");
				write(newsock, body, strlen(body));

			} else if (strcmp(path, "/cat-tongue.jpg")==0) {
				FILE *image = fopen("./cat-tongue.jpg", "rb");
				if (image == NULL) {
					httpStatusResponse = "404 NOT FOUND";
					snprintf(body, sizeof(body), "<h1>Image not found.</h1>");
					snprintf(header, sizeof(header), "HTTP/1.1 %s\r\nContent-Type: text/html\r\nContent-Length: %ld\r\n\r\n", httpStatusResponse, strlen(body));
					write(newsock, header, strlen(header));
					write(newsock, body, strlen(body));
				} else {
					fseek(image, 0, SEEK_END);
					long image_size = ftell(image);
					fseek(image, 0, SEEK_SET);

					sprintf(header,
							"HTTP/1.1 200 OK\r\n"
							"Content-Type: image/jpeg\r\n"
							"Content-Length: %ld\r\n"
							"\r\n",
							image_size);

					write(newsock, header, strlen(header));

					char *image_buffer = malloc(image_size);
					if (image_buffer != NULL) {
						fread(image_buffer, 1, image_size, image);
						long total_sent = 0;
						while (total_sent < image_size) {
							int sent = write(newsock, image_buffer + total_sent, image_size - total_sent);
							if (sent <= 0) break;
							total_sent += sent;
						}
						free(image_buffer);
					}
					fclose(image);

				}
			}
			else {
				httpStatusResponse = "404 NOT FOUND";
				snprintf(body, strlen(body), "<h1>%s path doesn't exist.</h1>", path);
				snprintf(header, strlen(header), 
						"HTTP/1.1 %s\r\n"
						"Content-Type: text/html\r\n"
						"Content-Length: %ld\r\n"
						"\r\n",
						httpStatusResponse, strlen(body) 
				       );
				n = write(newsock, header, strlen(header));
				if (n<0) error("Error on writing to socket.");
				write(newsock, body, strlen(body));

			}
		} else {
			httpStatusResponse = "501 NOT IMPLEMENTED";
			snprintf(body, strlen(body), "<h1>%s method isn't implemented yet.</h1>", method);
			snprintf(header, strlen(header), 
					"HTTP/1.1 %s\r\n"
					"Content-Type: text/html\r\n"
					"Content-Length: %ld\r\n"
					"\r\n",
					httpStatusResponse, strlen(body) 
				);
			n = write(newsock, header, strlen(header));
			if (n<0) error("Error on writing to socket.");
			write(newsock, body, strlen(body));
		}

		// switch (httpStatusCode) {
		// 	case 200: httpStatusResponse = "200 OK";
		// 		  sprintf(body, "<h1>Hi from the server!</h1><br><br><h1>Good Morning!!!!</h1><br><img src=\"/cat-tongue.jpg\" height=\"400\" width=\"600\">");
		// 		  break;
		// 	case 404: httpStatusResponse = "404 NOT FOUND";
		// 		  sprintf(body, "<h1>%s path doesn't exist.</h1>", path);
		// 		  break;
		// 	case 501: httpStatusResponse = "501 NOT IMPLEMENTED";
		// 		  sprintf(body, "<h1>%s method isn't implemented yet.</h1>", method);
		// 		  break;
		// 	default: printf("System error!");
		// }
		// sprintf(header, 
		// 		"HTTP/1.1 %s\r\n"
		// 		"Content-Type: text/html\r\n"
		// 		"Content-Length: %ld\r\n"
		// 		"\r\n",
		// 		httpStatusResponse, strlen(body) 
		//        );
		printf("\n%s\n",buffer);
		printf("%s\n",header);
		printf("%s\n",body);
			   
		free(buffer);
		free(method);
		free(path);
		free(version);

		close(newsock);
		ptr = tempptr = 0;
	}

	shutdown(sock, SHUT_WR);
	close(sock);

	return EXIT_SUCCESS;
}
