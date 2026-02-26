//
//  Copyright (c) 2015, 2018, 2022
//  by Mike Romberg ( mike-romberg@comcast.net )
//
//  This file may be distributed under terms of the GPL
//
#include "rdb.h"
#include "log.h"
#include "x11graphics.h"

#include <algorithm>


ResDB::ResDB(void)
    : _g(nullptr) {
}


ResDB::~ResDB(void) {
}


unsigned long ResDB::getColor(const std::string &name) const {
    if (_g)
        return _g->allocColor(getResource(name));

    logBug << "Graphics not set in getColor()" << std::endl;
    return 0;
}


unsigned long ResDB::getColor(const std::string &name,
  const std::string &deflt) const {

    if (_g)
        return _g->allocColor(getResourceOrUseDefault(name, deflt));

    logBug << "Graphics not set in getColor()" << std::endl;
    return 0;
}


std::string ResDB::getResource(const std::string &name) const {
    opt o = getOptResource(name);

    if (!o)
        logFatal << "resource: " << name << " not found." << std::endl;

    return o.value();
}


std::string ResDB::getResourceOrUseDefault(const std::string &name,
  const std::string &defaultVal) const {

    opt o = getOptResource(name);

    if (!o)
        return defaultVal;

    return o.value();
}


bool ResDB::isResourceTrue(const std::string &name) const {
    opt o = getOptResource(name);

    if (!o)
        return false;

    std::string val = o.value();

    // Normalize to lowercase for comparison
    std::transform(val.begin(), val.end(), val.begin(), ::tolower);

    // Accept "true" or "1" as true
    return val == "true" || val == "1";
}

bool ResDB::isResourceTrue(const std::string &name, bool def) const {
    opt o = getOptResource(name);

    if (!o)
        return def;

    std::string val = o.value();

    // Normalize to lowercase
    std::transform(val.begin(), val.end(), val.begin(),
                   [](unsigned char c){ return std::tolower(c); });

    if (val == "true" || val == "1")
        return true;

    if (val == "false" || val == "0")
        return false;

    // If it's garbage, fall back to default instead of silently false
    return def;
}
