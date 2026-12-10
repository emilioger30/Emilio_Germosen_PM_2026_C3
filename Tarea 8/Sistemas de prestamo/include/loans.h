#ifndef LOANS_H
#define LOANS_H

#include "models.h"

void loans_menu(AppContext *ctx);
Loan *find_loan_by_id(Loan *head, int id);
Loan *find_loan_by_client_id(Loan *head, int client_id);
int loan_has_vehicle(Loan *head, int vehicle_id);
int loan_has_client(Loan *head, int client_id);
void list_loans(const AppContext *ctx);
double calculate_monthly_payment(double principal, double annual_rate_percent, int months);
void generate_monthly_schedule(AppContext *ctx, Loan *loan);

#endif /* LOANS_H */
