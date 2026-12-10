#include "clients.h"
#include "loans.h"
#include "vehicles.h"
#include "storage.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Client *find_client_by_id(Client *head, int id) {
    Client *current = head;
    while (current != NULL) {
        if (current->id == id) return current;
        current = current->next;
    }
    return NULL;
}

Client *find_client_by_cedula(Client *head, const char *cedula) {
    Client *current = head;
    while (current != NULL) {
        if (strcmp(current->cedula, cedula) == 0) return current;
        current = current->next;
    }
    return NULL;
}

int client_exists(Client *head, int id) {
    return find_client_by_id(head, id) != NULL;
}

static Client *create_client_node(int id, const char *name, const char *cedula, const char *phone, const char *address) {
    Client *node = (Client *)malloc(sizeof(Client));
    if (node == NULL) {
        printf("Error: no se pudo asignar memoria para el cliente.\n");
        return NULL;
    }
    node->id = id;
    safe_copy(node->full_name, sizeof(node->full_name), name);
    safe_copy(node->cedula, sizeof(node->cedula), cedula);
    safe_copy(node->phone, sizeof(node->phone), phone);
    safe_copy(node->address, sizeof(node->address), address);
    node->next = NULL;
    return node;
}

static void append_client(AppContext *ctx, Client *node) {
    if (ctx->clients == NULL) {
        ctx->clients = node;
    } else {
        Client *current = ctx->clients;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = node;
    }
}

static void register_client(AppContext *ctx) {
    char name[MAX_NAME];
    char cedula[MAX_CEDULA];
    char phone[MAX_PHONE];
    char address[MAX_ADDRESS];
    Client *node;

    printf("\n--- Registrar cliente ---\n");
    if (!read_string("Nombre completo: ", name, sizeof(name))) {
        printf("Entrada invalida.\n");
        return;
    }
    if (!read_string("Cedula/Identificador: ", cedula, sizeof(cedula))) {
        printf("Entrada invalida.\n");
        return;
    }
    if (find_client_by_cedula(ctx->clients, cedula) != NULL) {
        printf("Error: ya existe un cliente con esa cedula/identificador.\n");
        return;
    }
    if (!read_string("Telefono: ", phone, sizeof(phone))) {
        printf("Entrada invalida.\n");
        return;
    }
    if (!read_string("Direccion: ", address, sizeof(address))) {
        printf("Entrada invalida.\n");
        return;
    }

    node = create_client_node(ctx->next_client_id++, name, cedula, phone, address);
    if (node == NULL) return;

    append_client(ctx, node);
    save_clients(ctx, "data");
    printf("Cliente registrado correctamente (ID: %d).\n", node->id);
}

void list_clients(Client *head) {
    Client *current = head;
    printf("\n--- Clientes registrados ---\n");
    if (current == NULL) {
        printf("No hay clientes registrados.\n");
        return;
    }
    printf("%-5s %-25s %-15s %-15s %-25s\n", "ID", "Nombre", "Cedula", "Telefono", "Direccion");
    printf("-----------------------------------------------------------------------------------------------\n");
    while (current != NULL) {
        printf("%-5d %-25s %-15s %-15s %-25s\n",
               current->id, current->full_name, current->cedula, current->phone, current->address);
        current = current->next;
    }
}

static void show_client_details(const AppContext *ctx) {
    char input[50];
    Client *client = NULL;
    Loan *loan;

    printf("\n--- Consultar cliente ---\n");
    printf("Ingrese cedula o ID del cliente: ");
    if (!read_line(input, sizeof(input)) || input[0] == '\0') {
        printf("Entrada invalida.\n");
        return;
    }

    /* Try as ID first if numeric */
    {
        char *endptr;
        long val = strtol(input, &endptr, 10);
        if (*endptr == '\0') {
            client = find_client_by_id(ctx->clients, (int)val);
        }
    }
    if (client == NULL) {
        client = find_client_by_cedula(ctx->clients, input);
    }

    if (client == NULL) {
        printf("No se encontro el cliente.\n");
        return;
    }

    printf("\nDatos del cliente:\n");
    printf("  ID: %d\n", client->id);
    printf("  Nombre: %s\n", client->full_name);
    printf("  Cedula: %s\n", client->cedula);
    printf("  Telefono: %s\n", client->phone);
    printf("  Direccion: %s\n", client->address);

    loan = find_loan_by_client_id(ctx->loans, client->id);
    if (loan == NULL) {
        printf("  Prestamo asociado: (ninguno)\n");
    } else {
        Vehicle *v = find_vehicle_by_id(ctx->vehicles, loan->vehicle_id);
        printf("  Prestamo asociado: ID %d | Vehiculo: %s %s | Saldo pendiente: %.2f\n",
               loan->id,
               v ? v->brand : "(no encontrado)",
               v ? v->model : "",
               loan->remaining_balance);
    }
}

static void delete_client(AppContext *ctx) {
    int id = 0;
    Client *current = ctx->clients;
    Client *previous = NULL;

    printf("\n--- Eliminar cliente ---\n");
    if (!read_int("Ingrese el ID del cliente a eliminar: ", &id)) {
        printf("ID invalido.\n");
        return;
    }

    if (loan_has_client(ctx->loans, id)) {
        printf("No se puede eliminar: el cliente tiene un prestamo asociado.\n");
        return;
    }

    while (current != NULL && current->id != id) {
        previous = current;
        current = current->next;
    }

    if (current == NULL) {
        printf("No se encontro un cliente con ID %d.\n", id);
        return;
    }

    if (previous == NULL) {
        ctx->clients = current->next;
    } else {
        previous->next = current->next;
    }

    free(current);
    save_clients(ctx, "data");
    printf("Cliente eliminado correctamente.\n");
}

void clients_menu(AppContext *ctx) {
    int option = -1;
    while (option != 0) {
        printf("\n========== GESTION DE CLIENTES ==========\n");
        printf("1. Agregar cliente\n");
        printf("2. Buscar/visualizar cliente (cedula o ID)\n");
        printf("3. Listar clientes\n");
        printf("4. Eliminar cliente\n");
        printf("0. Volver al menu principal\n");
        printf("Seleccione una opcion: ");

        if (!read_int("", &option)) {
            printf("Opcion invalida.\n");
            option = -1;
            continue;
        }

        switch (option) {
            case 1: register_client(ctx); break;
            case 2: show_client_details(ctx); break;
            case 3: list_clients(ctx->clients); break;
            case 4: delete_client(ctx); break;
            case 0: break;
            default: printf("Opcion no valida.\n"); break;
        }
    }
}
