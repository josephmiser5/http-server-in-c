#include <errno.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  // Disable output buffering
  setbuf(stdout, NULL);
  setbuf(stderr, NULL);
  char *okmsg = "HTTP/1.1 200 OK\r\n\r\n";
  char recv_data[1024];

  // You can use print statements as follows for debugging, they'll be visible
  // when running tests.
  printf("Logs from your program will appear here!\n");

  // TODO: Uncomment the code below to pass the first stage
  //
  int server_fd, client_addr_len;
  struct sockaddr_in client_addr;

  server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd == -1) {
    printf("Socket creation failed: %s...\n", strerror(errno));
    return 1;
  }

  pid_t childpid;

  int clientSock;

  // Since the tester restarts your program quite often, setting SO_REUSEADDR
  // ensures that we don't run into 'Address already in use' errors
  int reuse = 1;
  if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) <
      0) {
    printf("SO_REUSEADDR failed: %s \n", strerror(errno));
    return 1;
  }

  struct sockaddr_in serv_addr = {
      .sin_family = AF_INET,
      .sin_port = htons(4221),
      .sin_addr = {htonl(INADDR_ANY)},
  };

  if (bind(server_fd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) != 0) {
    printf("Bind failed: %s \n", strerror(errno));
    return 1;
  }

  int connection_backlog = 5;
  if (listen(server_fd, connection_backlog) != 0) {
    printf("Listen failed: %s \n", strerror(errno));
    return 1;
  }

  int serv_addr_len = sizeof(serv_addr);

  int count = 0;
  while (1) {

    int client_fd =
        accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);

    if (client_fd < 0) {
      exit(1);
    }
    if ((childpid = fork()) == 0) {

      printf("Waiting for a client to connect...\n");
      client_addr_len = sizeof(client_addr);

      recv(client_fd, recv_data, 1024, 0);

      char *emptyPath = "/";
      char *echoPath = "echo";
      char *userAgentPath = "user-agent";
      char *filePath = "files";
      char *post = "POST";
      char *get = "GET";
      char file_open[1024];
      char intFilebuf[1024];
      char fileRead[1024];
      char destBuf[1024];
      destBuf[0] = '\0';

      // This block parses the req path
      const char *reqStr = recv_data;
      const char *start_of_path = strchr(reqStr, ' ') + 1;
      const char *start_of_version = strchr(start_of_path, ' ');
      char path[(start_of_version + 1) - start_of_path];
      strncpy(path, start_of_path, start_of_version - start_of_path);
      path[start_of_version - start_of_path] = '\0';
      char *pathTok;
      char *restPath;
      char *fullPath = strdup(path);
      restPath = fullPath;
      char *pathArray[10];
      pathArray[0] = 0;
      char *contentArr[1024];

      int pathItr = 0;
      while ((pathTok = strtok_r(restPath, "/", &restPath))) {
        pathArray[pathItr] = pathTok;
        pathItr++;
      }
      char echoBuf[1024];
      char echoIntBuf[1024];

      char bufAgent[1024];
      char bufIntAgent[1024];

      const char *typeOf = recv_data;
      const char *startType = strchr(typeOf, ' ');
      char typeReq[startType - typeOf];
      strncpy(typeReq, typeOf, startType - typeOf);
      typeReq[startType - typeOf] = '\0';
      printf("%s", typeReq);

      if (pathArray[0] != 0) {
        if (strcmp(pathArray[0], echoPath) == 0) {
          char *echoMsg =
              "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nContent-Length: ";
          int lenMsg = strlen(pathArray[1]);
          sprintf(echoIntBuf, "%d", lenMsg);
          strcpy(echoBuf, echoMsg);
          strcat(echoBuf, echoIntBuf);
          strcat(echoBuf, "\r\n\r\n");
          strcat(echoBuf, pathArray[1]);
          okmsg = echoBuf;
        } else if (strcmp(pathArray[0], filePath) == 0 &&
                   strcmp(get, typeReq) == 0) {
          strcpy(destBuf, argv[2]);
          strcat(destBuf, pathArray[1]);
          FILE *f_out = fopen(destBuf, "r");
          if (f_out == NULL) {
            char *funmsg = "HTTP/1.1 404 Not Found\r\n\r\n";
            send(client_fd, funmsg, strlen(funmsg), 0);
          } else {
            char funBuf[1024];
            char *fileMsg = "HTTP/1.1 200 OK\r\nContent-Type: "
                            "application/octet-stream\r\nContent-Length: ";
            while (fgets(fileRead, 1024, f_out) != NULL) {
              strcat(funBuf, fileRead);
            }
            int file_len = strlen(funBuf);
            sprintf(intFilebuf, "%d", file_len);
            strcpy(file_open, fileMsg);
            strcat(file_open, intFilebuf);
            strcat(file_open, "\r\n\r\n");
            strcat(file_open, funBuf);
            send(client_fd, file_open, strlen(file_open), 0);
          }
          fclose(f_out);
        } else if (strcmp(pathArray[0], filePath) == 0 &&
                   strcmp(post, typeReq) == 0) {
          char *toContent;
          char *restContent;
          char *content = strdup(recv_data);
          restContent = content;
          int contItr = 0;
          while ((toContent = strtok_r(restContent, "\r\n", &restContent))) {
            contentArr[contItr] = toContent;
            contItr++;
          }
          strcpy(destBuf, argv[2]);
          strcat(destBuf, pathArray[1]);
          FILE *f_out = fopen(destBuf, "w");
          printf("%s", destBuf);
          fprintf(f_out, contentArr[4]);
          fclose(f_out);
          char *msg = "HTTP/1.1 201 Created\r\n\r\n";
          send(client_fd, msg, strlen(msg), 0);

        } else if (strcmp(pathArray[0], userAgentPath) == 0) {
          char *tokKey;
          char *restKey;
          char *fullKey = strdup(recv_data);
          restKey = fullKey;
          char *keyArray[1024];

          int keyItr = 0;
          while ((tokKey = strtok_r(restKey, "\r\n", &restKey))) {
            keyArray[keyItr] = tokKey;
            keyItr++;
          }
          char *userAgentVal = NULL;
          for (int i = 1; i < keyItr; i++) {
            if (strncmp(keyArray[i], "User-Agent:", 11) == 0) {
              userAgentVal = strchr(keyArray[i], ' ') + 1;
              break;
            }
          }
          printf("%s", "---------------");
          if (userAgentVal == NULL) {
            okmsg = "HTTP/1.1 404 Not Found\r\n\r\n";
          } else {

            char *msgAgent = "HTTP/1.1 200 OK\r\nContent-Type: "
                             "text/plain\r\nContent-Length: ";
            int lenAgent = strlen(userAgentVal);
            sprintf(bufIntAgent, "%d", lenAgent);
            printf("%s", bufIntAgent);
            strcpy(bufAgent, msgAgent);
            strcat(bufAgent, bufIntAgent);
            strcat(bufAgent, "\r\n\r\n");
            strcat(bufAgent, userAgentVal);
            okmsg = bufAgent;
          }
        } else {
          okmsg = "HTTP/1.1 404 Not Found\r\n\r\n";
        }
      }

      send(client_fd, okmsg, strlen(okmsg), 0);

      printf("Client connected\n");

      close(server_fd);
    }
  }

  return 0;
}
