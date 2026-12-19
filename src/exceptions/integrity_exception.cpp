#include "exceptions/integrity_exception.h"

IntegrityException::IntegrityException(std::string message) : DataCorruptionException(message) {}

std::string IntegrityException::title() const { return "Нарушена целостность данных"; }
