/*============================================================================
Contents   :  [DishForm.h]

Author     : Chin Qing You
LastUpdate : 2026/12/28
-----------------------------------------------------------------------------

============================================================================*/
#ifndef DISHFORM_H
#define DISHFORM_H

#include <deque>
#include "Ingredient.h"

// What kind of dish it is: gyoza, pie, pasta... The AI chooses one of the few we offer.
struct DishForm
{
    const char* name;           // the last word of the English name
    const char* nameJa;         // the end of the Japanese name
    const char* method;         // cook_method
    const char* fits;           // tags of the mains it can be made of, "" = all of them
    bool        dessert;        // only offered when sweet is the strongest taste
    const char* look;           // for the picture
};

int DishFormCount();
const DishForm& GetDishForm(int index);
const DishForm* FindDishForm(const string& name);       // nullptr if there is none

// Up to 4 forms for these ingredients. recent = the forms of the last dishes, they are left out.
vector<const DishForm*> OfferDishForms(const vector<Ingredient>& items, const deque<string>& recent);

#endif
