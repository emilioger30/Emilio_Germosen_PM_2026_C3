#ifndef MODELS_H
#define MODELS_H

#include <stdbool.h>

#define MAX_BRAND 50
#define MAX_MODEL 50
#define MAX_NAME 100
#define MAX_CEDULA 30
#define MAX_PHONE 30
#define MAX_ADDRESS 150
#define MAX_DATE 20
#define MAX_STATUS 20

typedef enum {
    PAYMENT_PENDING = 0,
    PAYMENT_PAID = 1,
    PAYMENT_LATE = 2
} PaymentStatus;

typedef struct Vehicle {
    int id;
    char brand[MAX_BRAND];
    char model[MAX_MODEL];
    int year;
    struct Vehicle *next;
} Vehicle;

typedef struct Client {
    int id;
    char full_name[MAX_NAME];
    char cedula[MAX_CEDULA];
    char phone[MAX_PHONE];
    char address[MAX_ADDRESS];
    struct Client *next;
} Client;

typedef struct Loan {
    int id;
    int client_id;
    int vehicle_id;
    double vehicle_price;
    double down_payment;
    double financed_amount;
    double annual_interest_rate; /* porcentaje anual, ej: 12.5 */
    int months;
    double monthly_payment;
    char start_date[MAX_DATE]; /* YYYY-MM-DD */
    double remaining_balance;
    struct Loan *next;
} Loan;

typedef struct MonthlyPayment {
    int id;
    int loan_id;
    int month_number; /* 1..n */
    char due_date[MAX_DATE]; /* YYYY-MM-DD */
    double amount;
    PaymentStatus status;
    char paid_date[MAX_DATE]; /* YYYY-MM-DD o "" */
    struct MonthlyPayment *next;
} MonthlyPayment;

typedef struct ExtraPayment {
    int id;
    int loan_id;
    char date[MAX_DATE]; /* YYYY-MM-DD */
    double amount;
    struct ExtraPayment *next;
} ExtraPayment;

typedef struct AppContext {
    Vehicle *vehicles;
    Client *clients;
    Loan *loans; /* lista enlazada de prestamos */
    MonthlyPayment *monthly_payments;
    ExtraPayment *extra_payments;
    int next_vehicle_id;
    int next_client_id;
    int next_loan_id;
    int next_monthly_payment_id;
    int next_extra_payment_id;
} AppContext;

#endif /* MODELS_H */
