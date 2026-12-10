#include "vehicles.h"
#include "loans.h"
#include "storage.h"
#include "utils.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int vehicle_duplicate_exists(Vehicle *head, const char *brand, const char *model, int year) {
    Vehicle *current = head;
    while (current != NULL) {
        if (current->year == year &&
            strcmp(current->brand, brand) == 0 &&
            strcmp(current->model, model) == 0) {
            return 1;
        }
        current = current->next;
    }
    return 0;
}

Vehicle *find_vehicle_by_id(Vehicle *head, int id) {
    Vehicle *current = head;
    while (current != NULL) {
        if (current->id == id) return current;
        current = current->next;
    }
    return NULL;
}

int vehicle_exists(Vehicle *head, int id) {
    return find_vehicle_by_id(head, id) != NULL;
}

static Vehicle *create_vehicle_node(int id, const char *brand, const char *model, int year) {
    Vehicle *node = (Vehicle *)malloc(sizeof(Vehicle));
    if (node == NULL) {
        printf("Error: no se pudo asignar memoria para el vehiculo.\n");
        return NULL;
    }
    node->id = id;
    safe_copy(node->brand, sizeof(node->brand), brand);
    safe_copy(node->model, sizeof(node->model), model);
    node->year = year;
    node->next = NULL;
    return node;
}

static void append_vehicle(AppContext *ctx, Vehicle *node) {
    if (ctx->vehicles == NULL) {
        ctx->vehicles = node;
    } else {
        Vehicle *current = ctx->vehicles;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = node;
    }
}

static void register_vehicle(AppContext *ctx) {
    char brand[MAX_BRAND];
    char model[MAX_MODEL];
    int year = 0;
    Vehicle *node;

    printf("\n--- Registrar vehiculo ---\n");
    if (!read_string("Marca: ", brand, sizeof(brand))) {
        printf("Entrada invalida.\n");
        return;
    }
    if (!read_string("Modelo: ", model, sizeof(model))) {
        printf("Entrada invalida.\n");
        return;
    }
    if (!read_int("Ano de fabricacion: ", &year) || year < 1900 || year > 2100) {
        printf("Ano invalido.\n");
        return;
    }
    if (vehicle_duplicate_exists(ctx->vehicles, brand, model, year)) {
        printf("Error: ya existe un vehiculo registrado con esa marca, modelo y ano.\n");
        return;
    }

    node = create_vehicle_node(ctx->next_vehicle_id++, brand, model, year);
    if (node == NULL) return;

    append_vehicle(ctx, node);
    save_vehicles(ctx, "data");
    printf("Vehiculo registrado correctamente (ID: %d).\n", node->id);
}

void list_vehicles(Vehicle *head) {
    Vehicle *current = head;
    printf("\n--- Vehiculos registrados ---\n");
    if (current == NULL) {
        printf("No hay vehiculos registrados.\n");
        return;
    }
    printf("%-5s %-20s %-20s %-6s\n", "ID", "Marca", "Modelo", "Ano");
    printf("-----------------------------------------------------------\n");
    while (current != NULL) {
        printf("%-5d %-20s %-20s %-6d\n", current->id, current->brand, current->model, current->year);
        current = current->next;
    }
}

static void search_vehicles(Vehicle *head) {
    char term[60];
    Vehicle *current = head;
    int found = 0;

    printf("\n--- Buscar vehiculo por marca o modelo ---\n");
    if (!read_string("Ingrese marca o modelo a buscar: ", term, sizeof(term))) {
        printf("Entrada invalida.\n");
        return;
    }

    printf("%-5s %-20s %-20s %-6s\n", "ID", "Marca", "Modelo", "Ano");
    printf("-----------------------------------------------------------\n");
    while (current != NULL) {
        /* Busqueda simple case-insensitive parcial */
        char brand_lower[50];
        char model_lower[50];
        char term_lower[60];
        size_t i;
        safe_copy(brand_lower, sizeof(brand_lower), current->brand);
        safe_copy(model_lower, sizeof(model_lower), current->model);
        safe_copy(term_lower, sizeof(term_lower), term);
        for (i = 0; brand_lower[i]; i++) brand_lower[i] = (char)tolower((unsigned char)brand_lower[i]);
        for (i = 0; model_lower[i]; i++) model_lower[i] = (char)tolower((unsigned char)model_lower[i]);
        for (i = 0; term_lower[i]; i++) term_lower[i] = (char)tolower((unsigned char)term_lower[i]);

        if (strstr(brand_lower, term_lower) != NULL || strstr(model_lower, term_lower) != NULL) {
            printf("%-5d %-20s %-20s %-6d\n", current->id, current->brand, current->model, current->year);
            found = 1;
        }
        current = current->next;
    }

    if (!found) {
        printf("No se encontraron vehiculos con ese criterio.\n");
    }
}

static void delete_vehicle(AppContext *ctx) {
    int id = 0;
    Vehicle *current = ctx->vehicles;
    Vehicle *previous = NULL;

    printf("\n--- Eliminar vehiculo ---\n");
    if (!read_int("Ingrese el ID del vehiculo a eliminar: ", &id)) {
        printf("ID invalido.\n");
        return;
    }

    if (loan_has_vehicle(ctx->loans, id)) {
        printf("No se puede eliminar: el vehiculo esta asociado a un prestamo.\n");
        return;
    }

    while (current != NULL && current->id != id) {
        previous = current;
        current = current->next;
    }

    if (current == NULL) {
        printf("No se encontro un vehiculo con ID %d.\n", id);
        return;
    }

    if (previous == NULL) {
        ctx->vehicles = current->next;
    } else {
        previous->next = current->next;
    }

    free(current); /* Liberacion de memoria dinamica */
    save_vehicles(ctx, "data");
    printf("Vehiculo eliminado correctamente.\n");
}

void vehicles_menu(AppContext *ctx) {
    int option = -1;
    while (option != 0) {
        printf("\n========== GESTION DE VEHICULOS ==========\n");
        printf("1. Registrar vehiculo\n");
        printf("2. Listar vehiculos\n");
        printf("3. Buscar vehiculo por marca o modelo\n");
        printf("4. Eliminar vehiculo\n");
        printf("0. Volver al menu principal\n");
        printf("Seleccione una opcion: ");

        if (!read_int("", &option)) {
            printf("Opcion invalida.\n");
            option = -1;
            continue;
        }

        switch (option) {
            case 1: register_vehicle(ctx); break;
            case 2: list_vehicles(ctx->vehicles); break;
            case 3: search_vehicles(ctx->vehicles); break;
            case 4: delete_vehicle(ctx); break;
            case 0: break;
            default: printf("Opcion no valida.\n"); break;
        }
    }
}
