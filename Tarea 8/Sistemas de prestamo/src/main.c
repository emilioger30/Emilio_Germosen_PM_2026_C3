#include "models.h"
#include "utils.h"
#include "storage.h"
#include "vehicles.h"
#include "clients.h"
#include "loans.h"
#include "payments.h"
#include "reports.h"

#include <stdio.h>
#include <stdlib.h>

static void show_main_banner(void) {
    printf("\n============================================================\n");
    printf("   SISTEMA DE GESTION DE PRESTAMOS PARA VEHICULOS\n");
    printf("============================================================\n");
}

static void consult_loan_status(AppContext *ctx) {
    int loan_id = 0;
    printf("\n--- Consultar estado de prestamos ---\n");
    list_loans(ctx);
    if (ctx->loans == NULL) return;

    printf("\nIngrese el ID del prestamo para ver su estado detallado (0 para volver): ");
    if (!read_int("", &loan_id)) {
        printf("Entrada invalida.\n");
        return;
    }
    if (loan_id == 0) return;

    update_overdue_statuses(ctx);
    show_loan_status_report(ctx, loan_id);
}

int main(void) {
    AppContext *ctx;
    int option = -1;

    /* Uso de calloc para asignar e inicializar el contexto principal en memoria dinamica */
    ctx = (AppContext *)calloc(1, sizeof(AppContext));
    if (ctx == NULL) {
        printf("Error critico: no se pudo asignar memoria para el contexto.\n");
        return 1;
    }

    init_context(ctx);

    if (!load_all_data(ctx, "data")) {
        printf("Advertencia: hubo problemas al cargar algunos datos. Se continuara con los datos disponibles.\n");
    } else {
        printf("Datos cargados correctamente desde la carpeta 'data'.\n");
    }

    while (option != 8) {
        show_main_banner();
        printf("1. Gestion de vehiculos\n");
        printf("2. Gestion de clientes\n");
        printf("3. Gestion de prestamos\n");
        printf("4. Registrar abonos\n");
        printf("5. Gestionar pagos mensuales\n");
        printf("6. Consultar estado de prestamos\n");
        printf("7. Generar reportes\n");
        printf("8. Salir\n");
        printf("------------------------------------------------------------\n");
        printf("Seleccione una opcion: ");

        if (!read_int("", &option)) {
            printf("Opcion invalida. Intente de nuevo.\n");
            option = -1;
            continue;
        }

        switch (option) {
            case 1:
                vehicles_menu(ctx);
                break;
            case 2:
                clients_menu(ctx);
                break;
            case 3:
                loans_menu(ctx);
                break;
            case 4:
                extra_payments_menu(ctx);
                break;
            case 5:
                monthly_payments_menu(ctx);
                break;
            case 6:
                consult_loan_status(ctx);
                break;
            case 7:
                reports_menu(ctx);
                break;
            case 8:
                if (!save_all_data(ctx, "data")) {
                    printf("Advertencia: hubo errores al guardar los datos.\n");
                } else {
                    printf("Datos guardados correctamente en la carpeta 'data'.\n");
                }
                printf("Saliendo del sistema...\n");
                break;
            default:
                printf("Opcion no valida. Seleccione una opcion del 1 al 8.\n");
                break;
        }
    }

    /* Liberacion de toda la memoria dinamica antes de salir */
    free_context(ctx);
    free(ctx);

    return 0;
}
