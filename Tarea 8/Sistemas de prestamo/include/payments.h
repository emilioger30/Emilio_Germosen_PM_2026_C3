#ifndef PAYMENTS_H
#define PAYMENTS_H

#include "models.h"

void extra_payments_menu(AppContext *ctx);
void monthly_payments_menu(AppContext *ctx);
void update_overdue_statuses(AppContext *ctx);
MonthlyPayment *find_monthly_payment_by_id(MonthlyPayment *head, int id);
double total_paid_monthly(const AppContext *ctx, int loan_id);
double total_extra_payments(const AppContext *ctx, int loan_id);

#endif /* PAYMENTS_H */
