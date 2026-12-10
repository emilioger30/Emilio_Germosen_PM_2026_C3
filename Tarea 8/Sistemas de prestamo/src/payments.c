#include "payments.h"
#include "loans.h"
#include "clients.h"
#include "vehicles.h"
#include "storage.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

MonthlyPayment *find_monthly_payment_by_id(MonthlyPayment *head, int id) {
    MonthlyPayment *current = head;
    while (current != NULL) {
        if (current->id == id) return current;
        current = current->next;
    }
    return NULL;
}

double total_paid_monthly(const AppContext *ctx, int loan_id) {
    double total = 0.0;
    MonthlyPayment *current = ctx->monthly_payments;
    while (current != NULL) {
        if (current->loan_id == loan_id && current->status == PAYMENT_PAID) {
            total += current->amount;
        }
        current = current->next;
    }
    return total;
}

double total_extra_payments(const AppContext *ctx, int loan_id) {
    double total = 0.0;
    ExtraPayment *current = ctx->extra_payments;
    while (current != NULL) {
        if (current->loan_id == loan_id) {
            total += current->amount;
        }
        current = current->next;
    }
    return total;
}

void update_overdue_statuses(AppContext *ctx) {
    char today[MAX_DATE];
    MonthlyPayment *current;
    get_today(today, sizeof(today));
    current = ctx->monthly_payments;
    while (current != NULL) {
        if (current->status == PAYMENT_PENDING) {
            if (compare_dates(current->due_date, today) < 0) {
                current->status = PAYMENT_LATE;
            }
        } else if (current->status == PAYMENT_LATE) {
            /* Si por alguna razon la fecha cambio, mantener consistente */
            if (compare_dates(current->due_date, today) >= 0) {
                current->status = PAYMENT_PENDING;
            }
        }
        current = current->next;
    }
}

static void list_extra_payments_for_loan(const AppContext *ctx, int loan_id) {
    ExtraPayment *current = ctx->extra_payments;
    int found = 0;
    printf("\n--- Historial de abonos (Prestamo ID %d) ---\n", loan_id);
    printf("%-5s %-12s %-12s\n", "ID", "Fecha", "Monto");
    printf("---------------------------------\n");
    while (current != NULL) {
        if (current->loan_id == loan_id) {
            printf("%-5d %-12s %-12.2f\n", current->id, current->date, current->amount);
            found = 1;
        }
        current = current->next;
    }
    if (!found) {
        printf("No hay abonos registrados para este prestamo.\n");
    }
}

/* El abono extraordinario reduce primero las cuotas futuras mas lejanas.
   Asi, el total de cuotas pendientes sigue coincidiendo con el saldo del prestamo. */
static void apply_extra_payment_to_schedule(AppContext *ctx, int loan_id, double amount, const char *date) {
    double remaining = amount;
    while (remaining > 0.005) {
        MonthlyPayment *current = ctx->monthly_payments;
        MonthlyPayment *latest = NULL;
        while (current != NULL) {
            if (current->loan_id == loan_id && current->status != PAYMENT_PAID &&
                current->amount > 0.005 &&
                (latest == NULL || current->month_number > latest->month_number)) {
                latest = current;
            }
            current = current->next;
        }
        if (latest == NULL) break;
        if (latest->amount <= remaining + 0.005) {
            remaining -= latest->amount;
            latest->amount = 0.0;
            latest->status = PAYMENT_PAID;
            safe_copy(latest->paid_date, sizeof(latest->paid_date), date);
        } else {
            latest->amount -= remaining;
            remaining = 0.0;
        }
    }
}

static void register_extra_payment(AppContext *ctx) {
    int loan_id = 0;
    double amount = 0.0;
    char date[MAX_DATE];
    Loan *loan;
    ExtraPayment *node;

    printf("\n--- Registrar abono extraordinario ---\n");
    list_loans(ctx);
    if (!read_int("ID del prestamo: ", &loan_id)) {
        printf("ID invalido.\n");
        return;
    }
    loan = find_loan_by_id(ctx->loans, loan_id);
    if (loan == NULL) {
        printf("Prestamo no encontrado.\n");
        return;
    }
    if (loan->remaining_balance <= 0.0) {
        printf("Este prestamo ya no tiene saldo pendiente.\n");
        return;
    }

    printf("Saldo pendiente actual: %.2f\n", loan->remaining_balance);
    if (!read_double("Monto del abono: ", &amount) || amount <= 0.0) {
        printf("Monto invalido.\n");
        return;
    }
    if (amount > loan->remaining_balance + 0.0001) {
        printf("Error: el abono no puede superar el saldo adeudado (%.2f).\n", loan->remaining_balance);
        return;
    }
    if (!read_date("Fecha del abono (YYYY-MM-DD): ", date, sizeof(date))) {
        printf("Fecha invalida. Use formato YYYY-MM-DD.\n");
        return;
    }

    node = (ExtraPayment *)malloc(sizeof(ExtraPayment));
    if (node == NULL) {
        printf("Error: no se pudo asignar memoria para el abono.\n");
        return;
    }
    node->id = ctx->next_extra_payment_id++;
    node->loan_id = loan_id;
    safe_copy(node->date, sizeof(node->date), date);
    node->amount = amount;
    node->next = NULL;

    /* Agregar al final de la lista enlazada */
    if (ctx->extra_payments == NULL) {
        ctx->extra_payments = node;
    } else {
        ExtraPayment *current = ctx->extra_payments;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = node;
    }

    apply_extra_payment_to_schedule(ctx, loan_id, amount, date);
    loan->remaining_balance -= amount;
    if (loan->remaining_balance < 0.0) loan->remaining_balance = 0.0;

    save_extra_payments(ctx, "data");
    save_monthly_payments(ctx, "data");
    save_loans(ctx, "data");

    printf("Abono registrado correctamente. Nuevo saldo pendiente: %.2f\n", loan->remaining_balance);
}

static void show_extra_history(AppContext *ctx) {
    int loan_id = 0;
    list_loans(ctx);
    if (!read_int("ID del prestamo para ver historial de abonos: ", &loan_id)) {
        printf("ID invalido.\n");
        return;
    }
    if (find_loan_by_id(ctx->loans, loan_id) == NULL) {
        printf("Prestamo no encontrado.\n");
        return;
    }
    list_extra_payments_for_loan(ctx, loan_id);
}

void extra_payments_menu(AppContext *ctx) {
    int option = -1;
    while (option != 0) {
        printf("\n========== GESTION DE ABONOS ==========\n");
        printf("1. Registrar abono extraordinario\n");
        printf("2. Ver historial de abonos por prestamo\n");
        printf("0. Volver al menu principal\n");
        printf("Seleccione una opcion: ");

        if (!read_int("", &option)) {
            printf("Opcion invalida.\n");
            option = -1;
            continue;
        }

        switch (option) {
            case 1: register_extra_payment(ctx); break;
            case 2: show_extra_history(ctx); break;
            case 0: break;
            default: printf("Opcion no valida.\n"); break;
        }
    }
}

/* ---------- Pagos mensuales ---------- */

static void list_monthly_payments_for_loan(const AppContext *ctx, int loan_id, int only_pending) {
    MonthlyPayment *current = ctx->monthly_payments;
    int found = 0;
    printf("\n%-5s %-6s %-12s %-12s %-12s %-12s\n", "ID", "Mes#", "Vence", "Monto", "Estado", "FechaPago");
    printf("--------------------------------------------------------------------------\n");
    while (current != NULL) {
        if (current->loan_id == loan_id) {
            if (!only_pending || current->status == PAYMENT_PENDING || current->status == PAYMENT_LATE) {
                printf("%-5d %-6d %-12s %-12.2f %-12s %-12s\n",
                       current->id,
                       current->month_number,
                       current->due_date,
                       current->amount,
                       payment_status_text(current->status),
                       current->paid_date[0] ? current->paid_date : "-");
                found = 1;
            }
        }
        current = current->next;
    }
    if (!found) {
        printf("No hay cuotas para mostrar con ese criterio.\n");
    }
}

static void consult_pending_installments(AppContext *ctx) {
    int loan_id = 0;
    printf("\n--- Consultar cuotas pendientes ---\n");
    list_loans(ctx);
    if (!read_int("ID del prestamo: ", &loan_id)) {
        printf("ID invalido.\n");
        return;
    }
    if (find_loan_by_id(ctx->loans, loan_id) == NULL) {
        printf("Prestamo no encontrado.\n");
        return;
    }
    update_overdue_statuses(ctx);
    list_monthly_payments_for_loan(ctx, loan_id, 1);
}

static void list_all_installments(AppContext *ctx) {
    int loan_id = 0;
    printf("\n--- Listar todas las cuotas ---\n");
    list_loans(ctx);
    if (!read_int("ID del prestamo: ", &loan_id)) {
        printf("ID invalido.\n");
        return;
    }
    if (find_loan_by_id(ctx->loans, loan_id) == NULL) {
        printf("Prestamo no encontrado.\n");
        return;
    }
    update_overdue_statuses(ctx);
    list_monthly_payments_for_loan(ctx, loan_id, 0);
}

static void register_monthly_payment(AppContext *ctx) {
    int loan_id = 0;
    int payment_id = 0;
    Loan *loan;
    MonthlyPayment *mp;
    char paid_date[MAX_DATE];

    printf("\n--- Registrar pago de cuota mensual ---\n");
    list_loans(ctx);
    if (!read_int("ID del prestamo: ", &loan_id)) {
        printf("ID invalido.\n");
        return;
    }
    loan = find_loan_by_id(ctx->loans, loan_id);
    if (loan == NULL) {
        printf("Prestamo no encontrado.\n");
        return;
    }

    update_overdue_statuses(ctx);
    printf("Cuotas del prestamo:\n");
    list_monthly_payments_for_loan(ctx, loan_id, 0);

    if (!read_int("ID de la cuota a pagar: ", &payment_id)) {
        printf("ID invalido.\n");
        return;
    }
    mp = find_monthly_payment_by_id(ctx->monthly_payments, payment_id);
    if (mp == NULL || mp->loan_id != loan_id) {
        printf("No se encontro la cuota indicada para este prestamo.\n");
        return;
    }
    if (mp->status == PAYMENT_PAID) {
        printf("Error: esta cuota ya fue pagada anteriormente.\n");
        return;
    }
    if (loan->remaining_balance <= 0.0) {
        printf("El prestamo no tiene saldo pendiente.\n");
        return;
    }
    if (mp->amount > loan->remaining_balance + 0.0001) {
        printf("Error: el monto de la cuota excede el saldo pendiente (%.2f). Ajuste el saldo con abonos/reportes.\n",
               loan->remaining_balance);
        return;
    }

    if (!read_date("Fecha de pago (YYYY-MM-DD): ", paid_date, sizeof(paid_date))) {
        printf("Fecha invalida. Use formato YYYY-MM-DD.\n");
        return;
    }

    mp->status = PAYMENT_PAID;
    safe_copy(mp->paid_date, sizeof(mp->paid_date), paid_date);

    loan->remaining_balance -= mp->amount;
    if (loan->remaining_balance < 0.0) loan->remaining_balance = 0.0;

    save_monthly_payments(ctx, "data");
    save_loans(ctx, "data");

    printf("Pago registrado correctamente. Saldo pendiente: %.2f\n", loan->remaining_balance);
}

void monthly_payments_menu(AppContext *ctx) {
    int option = -1;
    while (option != 0) {
        printf("\n========== GESTION DE PAGOS MENSUALES ==========\n");
        printf("1. Consultar cuotas pendientes\n");
        printf("2. Listar todas las cuotas de un prestamo\n");
        printf("3. Registrar pago de cuota\n");
        printf("0. Volver al menu principal\n");
        printf("Seleccione una opcion: ");

        if (!read_int("", &option)) {
            printf("Opcion invalida.\n");
            option = -1;
            continue;
        }

        switch (option) {
            case 1: consult_pending_installments(ctx); break;
            case 2: list_all_installments(ctx); break;
            case 3: register_monthly_payment(ctx); break;
            case 0: break;
            default: printf("Opcion no valida.\n"); break;
        }
    }
}
