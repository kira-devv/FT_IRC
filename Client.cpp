
#include "Client.hpp"

Client::Client() : fd(-1), registered(false), pass_ok(false) {}

Client::Client(int fd) : fd(fd), registered(false), pass_ok(false) {}