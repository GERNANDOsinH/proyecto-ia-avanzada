#pragma once
#include "ae/problem.hpp"
#include <string>

ProblemInstance parse_instance_numeric(const std::string& path);
ProblemInstance parse_instance_structured(const std::string& path);
int read_instance_numeric(const std::string& path);
int read_instance_structured(const std::string& path);
int read_instance(const std::string& path); // deteccion automatica de formato
