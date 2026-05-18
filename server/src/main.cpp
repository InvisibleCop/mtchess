#include "server/lib/network/network_server.hpp"

int main() {
    Network_server server(17500, 8, true);
    server.run();
}
