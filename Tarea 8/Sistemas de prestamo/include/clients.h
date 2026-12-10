#ifndef CLIENTS_H
#define CLIENTS_H

#include "models.h"

void clients_menu(AppContext *ctx);
Client *find_client_by_id(Client *head, int id);
Client *find_client_by_cedula(Client *head, const char *cedula);
void list_clients(Client *head);
int client_exists(Client *head, int id);

#endif /* CLIENTS_H */
