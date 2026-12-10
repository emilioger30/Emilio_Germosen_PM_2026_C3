#include "reports.h"
#include "loans.h"
#include "clients.h"
#include "vehicles.h"
#include "payments.h"
#include "storage.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int count_paid_installments(const AppContext *ctx, int loan_id) {
    int count = 0;
    MonthlyPayment *current = ctx->monthly_payments;
    while (current != NULL) {
        if (current->loan_id == loan_id && current->status == PAYMENT_PAID) {
            count++;
        }
        current = current->next;
    }
    return count;
}

static int count_pending_installments(const AppContext *ctx, int loan_id) {
    int count = 0;
    MonthlyPayment *current = ctx->monthly_payments;
    while (current != NULL) {
        if (current->loan_id == loan_id && current->status != PAYMENT_PAID) {
            count++;
        }
        current = current->next;
    }
    return count;
}

static void print_monthly_table(const AppContext *ctx, int loan_id) {
    MonthlyPayment *current = ctx->monthly_payments;
    printf("\nTabla de cuotas mensuales:\n");
    printf("----------------------------------------------------------------------------\n");
    printf("%-5s %-20s %-15s %-15s %-12s\n", "No.", "Mes", "Cuota", "Estado", "Fecha Pago");
    printf("----------------------------------------------------------------------------\n");

    while (current != NULL) {
        if (current->loan_id == loan_id) {
            char month_label[40];
            const char *name = month_name_from_date(current->due_date);
            int y = 0, m = 0, d = 0;
            char status_label[20];

            if (is_valid_date(current->due_date)) {
                sscanf(current->due_date, "%d-%d-%d", &y, &m, &d);
            }
            (void)m;
            (void)d;
            snprintf(month_label, sizeof(month_label), "%s %d", name, y);

            snprintf(status_label, sizeof(status_label), "[%s]", payment_status_text(current->status));

            printf("%-5d %-20s %-15.2f %-15s %-12s\n",
                   current->month_number,
                   month_label,
                   current->amount,
                   status_label,
                   (current->status == PAYMENT_PAID && current->paid_date[0]) ? current->paid_date : "-");
        }
        current = current->next;
    }
    printf("----------------------------------------------------------------------------\n");
}

static void print_extra_payments(const AppContext *ctx, int loan_id) {
    ExtraPayment *current = ctx->extra_payments;
    int found = 0;
    double total = 0.0;

    printf("\nHistorial de abonos extraordinarios:\n");
    printf("-----------------------------------------------\n");
    printf("%-5s %-12s %-12s\n", "ID", "Fecha", "Monto");
    printf("-----------------------------------------------\n");
    while (current != NULL) {
        if (current->loan_id == loan_id) {
            printf("%-5d %-12s %-12.2f\n", current->id, current->date, current->amount);
            total += current->amount;
            found = 1;
        }
        current = current->next;
    }
    if (!found) {
        printf("No hay abonos extraordinarios registrados.\n");
    } else {
        printf("-----------------------------------------------\n");
        printf("Total abonado: %.2f\n", total);
    }
}

void show_loan_status_report(const AppContext *ctx, int loan_id) {
    Loan *loan = find_loan_by_id(ctx->loans, loan_id);
    Client *client;
    Vehicle *vehicle;
    int paid_count;
    int pending_count;

    if (loan == NULL) {
        printf("Prestamo no encontrado.\n");
        return;
    }

    client = find_client_by_id(ctx->clients, loan->client_id);
    vehicle = find_vehicle_by_id(ctx->vehicles, loan->vehicle_id);
    paid_count = count_paid_installments(ctx, loan_id);
    pending_count = count_pending_installments(ctx, loan_id);

    printf("\n============================================================\n");
    printf("           REPORTE DE ESTADO DE PRESTAMO\n");
    printf("============================================================\n");
    printf("Nombre del cliente: %s\n", client ? client->full_name : "(no encontrado)");
    printf("Cedula: %s\n", client ? client->cedula : "-");
    printf("Vehiculo adquirido: %s %s %d\n",
           vehicle ? vehicle->brand : "(no encontrado)",
           vehicle ? vehicle->model : "",
           vehicle ? vehicle->year : 0);
    printf("------------------------------------------------------------\n");
    printf("Precio original:      %.2f\n", loan->vehicle_price);
    printf("Monto inicial:        %.2f\n", loan->down_payment);
    printf("Monto financiado:     %.2f\n", loan->financed_amount);
    printf("Tasa de interes:      %.2f%% anual\n", loan->annual_interest_rate);
    printf("Cuota mensual:        %.2f\n", loan->monthly_payment);
    printf("Cantidad total de cuotas: %d\n", loan->months);
    printf("Cantidad de cuotas pagadas: %d\n", paid_count);
    printf("Cantidad de cuotas pendientes: %d\n", pending_count);
    printf("Saldo actual pendiente: %.2f\n", loan->remaining_balance);
    printf("------------------------------------------------------------\n");

    print_monthly_table(ctx, loan_id);
    print_extra_payments(ctx, loan_id);

    printf("\nSALDO RESTANTE DE LA DEUDA: %.2f\n", loan->remaining_balance);
    printf("============================================================\n");
}

static void report_by_loan(AppContext *ctx) {
    int loan_id = 0;
    printf("\n--- Reporte individual por prestamo ---\n");
    list_loans(ctx);
    if (!read_int("ID del prestamo: ", &loan_id)) {
        printf("ID invalido.\n");
        return;
    }
    update_overdue_statuses(ctx);
    show_loan_status_report(ctx, loan_id);
}

static void report_all_loans(AppContext *ctx) {
    Loan *current = ctx->loans;
    if (current == NULL) {
        printf("No hay prestamos registrados.\n");
        return;
    }
    update_overdue_statuses(ctx);
    while (current != NULL) {
        show_loan_status_report(ctx, current->id);
        current = current->next;
    }
}

void reports_menu(AppContext *ctx) {
    int option = -1;
    while (option != 0) {
        printf("\n========== REPORTES ==========\n");
        printf("1. Reporte de estado por prestamo\n");
        printf("2. Reporte de todos los prestamos\n");
        printf("0. Volver al menu principal\n");
        printf("Seleccione una opcion: ");

        if (!read_int("", &option)) {
            printf("Opcion invalida.\n");
            option = -1;
            continue;
        }

        switch (option) {
            case 1: report_by_loan(ctx); break;
            case 2: report_all_loans(ctx); break;
            case 0: break;
            default: printf("Opcion no valida.\n"); break;
        }
    }
}
