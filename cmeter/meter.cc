//
//  Copyright (c) 1994, 1995, 2006, 2015, 2018
//  by Mike Romberg ( mike-romberg@comcast.net )
//
//  This file may be distributed under terms of the GPL
//

#include "meter.h"
#include "log.h"
#include "x11graphics.h"

#include <cmath>
#include <array>
#include <tuple>
#include <algorithm>

int Meter::_maxTitleWidth = 50;

Meter::Meter(const std::string &title, const std::string &legend)
    : _x(0), _y(0), _width(1), _height(1),
      _priority(1), _counter(0),
      _docaptions(false), _dolegends(false),
      _dousedlegends(false), _metric(false),
      _title(_x, _y, title, Label::BLSW),
      _legend(_x, _y, legend, "/", Label::BLSW),
      _fgColor(0), _bgColor(0), _topLabels(false),
      _usedLabel(_x, _y, "", Label::BLSE) {
}


Meter::~Meter(void) = default;


void Meter::checkResources(const ResDB &rdb) {
    _priority = std::stoul(rdb.getResourceOrUseDefault(resName() + "Priority",
        "10"));
    _fgColor = rdb.getColor("foreground");
    _bgColor = rdb.getColor("background");
    auto tcolor = rdb.getColor("meterLabelColor");
    _title.color(tcolor);
    _legend.color(tcolor);
    _topLabels = rdb.isResourceTrue("topLabels", true);
    _hMargin = std::stoi(rdb.getResourceOrUseDefault(resName() + "horizontalMargin", "10"));
    _vMargin = std::stoi(rdb.getResourceOrUseDefault(resName() + "verticalMargin", "6"));
    _usedLabel.color(tcolor);
}


void Meter::resize(int x, int y, int width, int height) {

  _x = x;
  _y = y;
  _width = std::max(width, 0) & ~1;  // enforce even width
  _height = std::max(height, 0);
}


int Meter::titleWidth(X11Graphics &g) const {
    return _title.width(g);
}


void Meter::drawLabels(X11Graphics &g) {
    if (!dolegends()) return;

    const int hSpacing = 6;
    int baselineY = _y - 5;
    int leftX = _x;

    // --- TITLE ---
    _title.move(leftX, baselineY);

    // --- LEGEND (aligned, not drifting) ---
    int legendX = leftX + _maxTitleWidth + hSpacing;
    _legend.move(legendX, baselineY);

    // --- RIGHT LABEL ---
    //if (_topLabels && !_usedLabel.empty()) {
    //    int usedX = _x + _width - _hMargin - _usedLabel.width(g);
    //    _usedLabel.move(usedX, baselineY);
    //}

    _title.draw(g);
    if (docaptions()) _legend.draw(g);
    //if (_topLabels && !_usedLabel.empty()) _usedLabel.draw(g);
}


void Meter::drawIfNeeded(X11Graphics &g) {
    if (!dolegends()) return;

    const int hSpacing = 6;
    int baselineY = _y - 5;
    int leftX = _x;

    _title.move(leftX, baselineY);

    int legendX = leftX + _maxTitleWidth + hSpacing;
    _legend.move(legendX, baselineY);

    //if (_topLabels && !_usedLabel.empty()) {
    //    int usedX = _x + _width - _hMargin - _usedLabel.width(g);
    //    _usedLabel.move(usedX, baselineY);
    //}

    _title.drawIfNeeded(g);
    if (docaptions()) _legend.drawIfNeeded(g);
    //if (_topLabels && !_usedLabel.empty()) _usedLabel.drawIfNeeded(g);
}



double Meter::scaleValue(double value, unsigned char &scale) const {
    // defaults if value is not found in scales table.
    scale = ' ';
    double scaled = std::abs(value);

    //  * Unfortunately, we have to do our comparisons by 1000s (otherwise
    //    a value of 1020, which is smaller than 1K, could end up
    //    being printed as 1020, which is wider than what can fit)
    //    However, we do divide by 1024, so a K really is a K, and not
    //    1000.
    //  * In addition, we need to compare against 999.5*1000, because
    //    999.5, if not rounded up to 1.0 K, will be rounded by the
    //    %.0f to be 1000, which is too wide.  So anything at or above
    //    999.5 needs to be bumped up.

    //label, SI scale, IEC (1024 = 1k) scale.
    static const std::array<std::tuple<unsigned char, double, double>, 11>
        scales = {
        {
            std::make_tuple('E', 0.9995 * 1e18, 1ULL << 60),
            std::make_tuple('P', 0.9995 * 1e15, 1ULL << 50),
            std::make_tuple('T', 0.9995 * 1e12, 1ULL << 40),
            std::make_tuple('G', 0.9995 * 1e9, 1ULL << 30),
            std::make_tuple('M', 0.9995 * 1e6, 1ULL << 20),
            std::make_tuple('K', 0.9995 * 1e3, 1ULL << 10),
            std::make_tuple(' ', 0.9995 * 1.0, 1.0),
            std::make_tuple('m', 0.9995 * 1e-3, 1e-3),
            std::make_tuple('u', 0.9995 * 1e-6, 1e-6),
            std::make_tuple('n', 0.9995 * 1e-9, 1e-9),
            std::make_tuple('p', 0.9995 * 1e-12, 1e-12)
            // add more if needed.
        }};

    // Look for value in the scales table and set the scale.
    auto sit = std::lower_bound(scales.begin(), scales.end(), value,
      [](const auto &a, const auto &b) { return b < std::get<1>(a); });
    if (sit != scales.end()) {
        scale = std::get<0>(*sit);
        scaled = value / (metric() ? std::get<1>(*sit) : std::get<2>(*sit));
    }

    return scaled;
}


bool Meter::requestevent(void) {
    logAssert(_priority != 0) << "meter " << name() << " invalid priority\n";
    _counter = (_counter + 1) % _priority;
    return !_counter;
}

int Meter::labelHeight(X11Graphics &g) const {
    if (!dolegends()) return 0;
    return g.textAscent() + g.textDescent() + _vMargin;
}
