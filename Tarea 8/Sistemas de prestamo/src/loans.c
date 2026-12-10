#include "loans.h"
#include "clients.h"
#include "vehicles.h"
#include "payments.h"
#include "storage.h"
#include "utils.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Loan *find_loan_by_id(Loan *head, int id) {
    Loan *current = head;
    while (current != NULL) {
        if (current->id == id) return current;
        current = current->next;
    }
    return NULL;
}

Loan *find_loan_by_client_id(Loan *head, int client_id) {
    Loan *current = head;
    while (current != NULL) {
        if (current->client_id == client_id) return current;
        current = current->next;
    }
    return NULL;
}

int loan_has_vehicle(Loan *head, int vehicle_id) {
    Loan *current = head;
    while (current != NULL) {
        if (current->vehicle_id == vehicle_id) return 1;
        current = current->next;
    }
    return 0;
}

int loan_has_client(Loan *head, int client_id) {
    return find_loan_by_client_id(head, client_id) != NULL;
}

double calculate_monthly_payment(double principal, double annual_rate_percent, int months) {
    double monthly_rate;
    double payment;
    if (months <= 0) return 0.0;
    if (principal <= 0.0) return 0.0;

    monthly_rate = (annual_rate_percent / 100.0) / 12.0;
    if (monthly_rate == 0.0) {
        payment = principal / months;
    } else {
        /* Formula de amortizacion francesa (cuota fija) */
        double factor = pow(1.0 + monthly_rate, months);
        payment = principal * (monthly_rate * factor) / (factor - 1.0);
    }
    return payment;
}

static Loan *create_loan_node(int id, int client_id, int vehicle_id, double vehicle_price,
                              double down_payment, double financed_amount, double annual_rate,
                              int months, double monthly_payment, const char *start_date) {
    Loan *node = (Loan *)malloc(sizeof(Loan));
    if (node == NULL) {
        printf("Error: no se pudo asignar memoria para el prestamo.\n");
        return NULL;
    }
    node->id = id;
    node->client_id = client_id;
    node->vehicle_id = vehicle_id;
    node->vehicle_price = vehicle_price;
    node->down_payment = down_payment;
    node->financed_amount = financed_amount;
    node->annual_interest_rate = annual_rate;
    node->months = months;
    node->monthly_payment = monthly_payment;
    safe_copy(node->start_date, sizeof(node->start_date), start_date);
    node->remaining_balance = monthly_payment * months; /* saldo total a pagar (capital + intereses) */
    node->next = NULL;
    return node;
}

static void append_loan(AppContext *ctx, Loan *node) {
    if (ctx->loans == NULL) {
        ctx->loans = node;
    } else {
        Loan *current = ctx->loans;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = node;
    }
}

static void append_monthly_payment(AppContext *ctx, MonthlyPayment *node) {
    if (ctx->monthly_payments == NULL) {
        ctx->monthly_payments = node;
    } else {
        MonthlyPayment *current = ctx->monthly_payments;
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = node;
    }
}

void generate_monthly_schedule(AppContext *ctx, Loan *loan) {
    int i;
    if (ctx == NULL || loan == NULL) return;

    for (i = 1; i <= loan->months; i++) {
        MonthlyPayment *mp = (MonthlyPayment *)malloc(sizeof(MonthlyPayment));
        if (mp == NULL) {
            printf("Error: no se pudo asignar memoria para la cuota mensual.\n");
            return;
        }
        mp->id = ctx->next_monthly_payment_id++;
        mp->loan_id = loan->id;
        mp->month_number = i;
        add_months_to_date(loan->start_date, i, mp->due_date, sizeof(mp->due_date));
        mp->amount = loan->monthly_payment;
        mp->status = PAYMENT_PENDING;
        mp->paid_date[0] = '\0';
        mp->next = NULL;
        append_monthly_payment(ctx, mp);
    }
}

static void register_loan(AppContext *ctx) {
    int client_id = 0;
    int vehicle_id = 0;
    double vehicle_price = 0.0;
    double down_payment = 0.0;
    double annual_rate = 0.0;
    int months = 0;
    char start_date[MAX_DATE];
    Client *client;
    Vehicle *vehicle;
    Loan *node;
    double financed_amount;
    double monthly_payment;
    double total_payable;
    double total_interest;

    printf("\n--- Registrar prestamo ---\n");
    if (ctx->clients == NULL) {
        printf("No hay clientes registrados. Registre un cliente primero.\n");
        return;
    }
    if (ctx->vehicles == NULL) {
        printf("No hay vehiculos registrados. Registre un vehiculo primero.\n");
        return;
    }

    list_clients(ctx->clients);
    if (!read_int("ID del cliente: ", &client_id)) {
        printf("ID invalido.\n");
        return;
    }
    client = find_client_by_id(ctx->clients, client_id);
    if (client == NULL) {
        printf("Cliente no encontrado.\n");
        return;
    }
    if (loan_has_client(ctx->loans, client_id)) {
        printf("Error: este cliente ya tiene un prestamo asociado.\n");
        return;
    }

    list_vehicles(ctx->vehicles);
    if (!read_int("ID del vehiculo: ", &vehicle_id)) {
        printf("ID invalido.\n");
        return;
    }
    vehicle = find_vehicle_by_id(ctx->vehicles, vehicle_id);
    if (vehicle == NULL) {
        printf("Vehiculo no encontrado.\n");
        return;
    }
    if (loan_has_vehicle(ctx->loans, vehicle_id)) {
        printf("Error: este vehiculo ya esta asociado a un prestamo.\n");
        return;
    }

    if (!read_double("Precio del vehiculo: ", &vehicle_price) || vehicle_price <= 0) {
        printf("Precio invalido.\n");
        return;
    }
    if (!read_double("Monto inicial (enganche): ", &down_payment) || down_payment < 0 || down_payment >= vehicle_price) {
        printf("Monto inicial invalido. Debe ser >= 0 y menor que el precio.\n");
        return;
    }
    if (!read_double("Tasa de interes anual (%%): ", &annual_rate) || annual_rate < 0 || annual_rate > 200) {
        printf("Tasa invalida.\n");
        return;
    }
    if (!read_int("Cantidad de meses: ", &months) || months <= 0 || months > 600) {
        printf("Cantidad de meses invalida.\n");
        return;
    }
    if (!read_date("Fecha de inicio (YYYY-MM-DD): ", start_date, sizeof(start_date))) {
        printf("Fecha invalida. Use formato YYYY-MM-DD.\n");
        return;
    }

    financed_amount = vehicle_price - down_payment;
    monthly_payment = calculate_monthly_payment(financed_amount, annual_rate, months);
    total_payable = monthly_payment * months;
    total_interest = total_payable - financed_amount;

    node = create_loan_node(ctx->next_loan_id++, client_id, vehicle_id, vehicle_price,
                            down_payment, financed_amount, annual_rate, months,
                            monthly_payment, start_date);
    if (node == NULL) return;

    append_loan(ctx, node);
    generate_monthly_schedule(ctx, node);

    save_loans(ctx, "data");
    save_monthly_payments(ctx, "data");

    printf("\nPrestamo registrado correctamente (ID: %d).\n", node->id);
    printf("Cliente: %s\n", client->full_name);
    printf("Vehiculo: %s %s (%d)\n", vehicle->brand, vehicle->model, vehicle->year);
    printf("Monto financiado: %.2f\n", financed_amount);
    printf("Cuota mensual calculada: %.2f\n", monthly_payment);
    printf("Interes total estimado: %.2f\n", total_interest);
    printf("Total a pagar (capital + intereses): %.2f\n", total_payable);
}

void list_loans(const AppContext *ctx) {
    Loan *current = ctx->loans;
    printf("\n--- Prestamos registrados ---\n");
    if (current == NULL) {
        printf("No hay prestamos registrados.\n");
        return;
    }
    printf("%-5s %-20s %-20s %-12s %-12s %-10s %-12s\n",
           "ID", "Cliente", "Vehiculo", "Financiado", "Cuota", "Meses", "Saldo");
    printf("--------------------------------------------------------------------------------------------------\n");
    while (current != NULL) {
        Client *c = find_client_by_id(ctx->clients, current->client_id);
        Vehicle *v = find_vehicle_by_id(ctx->vehicles, current->vehicle_id);
        char vehicle_label[45];
        if (v != NULL) {
            snprintf(vehicle_label, sizeof(vehicle_label), "%.20s %.20s", v->brand, v->model);
        } else {
            snprintf(vehicle_label, sizeof(vehicle_label), "(ID %d)", current->vehicle_id);
        }
        printf("%-5d %-20s %-20s %-12.2f %-12.2f %-10d %-12.2f\n",
               current->id,
               c ? c->full_name : "(no encontrado)",
               vehicle_label,
               current->financed_amount,
               current->monthly_payment,
               current->months,
               current->remaining_balance);
        current = current->next;
    }
}

static void view_loan_detail(const AppContext *ctx) {
    int id = 0;
    Loan *loan;
    Client *client;
    Vehicle *vehicle;

    if (!read_int("Ingrese el ID del prestamo: ", &id)) {
        printf("ID invalido.\n");
        return;
    }
    loan = find_loan_by_id(ctx->loans, id);
    if (loan == NULL) {
        printf("Prestamo no encontrado.\n");
        return;
    }
    client = find_client_by_id(ctx->clients, loan->client_id);
    vehicle = find_vehicle_by_id(ctx->vehicles, loan->vehicle_id);

    printf("\n--- Detalle del prestamo ---\n");
    printf("ID: %d\n", loan->id);
    printf("Cliente: %s (Cedula: %s)\n", client ? client->full_name : "(no encontrado)", client ? client->cedula : "-");
    printf("Vehiculo: %s %s %d\n", vehicle ? vehicle->brand : "(no encontrado)", vehicle ? vehicle->model : "", vehicle ? vehicle->year : 0);
    printf("Precio vehiculo: %.2f\n", loan->vehicle_price);
    printf("Monto inicial: %.2f\n", loan->down_payment);
    printf("Capital financiado: %.2f\n", loan->financed_amount);
    printf("Tasa anual: %.2f%%\n", loan->annual_interest_rate);
    printf("Plazo: %d meses\n", loan->months);
    printf("Cuota mensual: %.2f\n", loan->monthly_payment);
    printf("Fecha inicio: %s\n", loan->start_date);
    printf("Saldo pendiente: %.2f\n", loan->remaining_balance);
    printf("Interes total estimado: %.2f\n", (loan->monthly_payment * loan->months) - loan->financed_amount);
}

void loans_menu(AppContext *ctx) {
    int option = -1;
    while (option != 0) {
        printf("\n========== GESTION DE PRESTAMOS ==========\n");
        printf("1. Registrar prestamo\n");
        printf("2. Listar prestamos\n");
        printf("3. Ver detalle de prestamo\n");
        printf("0. Volver al menu principal\n");
        printf("Seleccione una opcion: ");

        if (!read_int("", &option)) {
            printf("Opcion invalida.\n");
            option = -1;
            continue;
        }

        switch (option) {
            case 1: register_loan(ctx); break;
            case 2: list_loans(ctx); break;
            case 3: view_loan_detail(ctx); break;
            case 0: break;
            default: printf("Opcion no valida.\n"); break;
        }
    }
}
