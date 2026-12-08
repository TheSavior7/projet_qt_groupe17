#pragma once
#include "FiltreTransaction.h"

class IAgregateurTransactions {
public:
    virtual ~IAgregateurTransactions() = default;
    virtual double somme(const FiltreTransaction &filtre) const = 0;
};
