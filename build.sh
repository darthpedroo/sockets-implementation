#!/bin/bash
mkdir build
g++ server_inet.cpp -o build/server_inet
g++ client_inet.cpp -o build/client_inet
