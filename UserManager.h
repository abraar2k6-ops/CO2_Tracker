#ifndef USERMANAGER_H
#define USERMANAGER_H

#include <memory>

#include "User/User.h"

class UserManager
{
public:
    std::unique_ptr<User> authenticate();
};

#endif
