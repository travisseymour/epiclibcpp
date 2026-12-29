//
//  saliency_map.cpp
//  Attention Classes
//
//  Originally created by Michael Walton on 1/15/14.
//  Boosting version (0.4.0); see saliency_map.h
//

#include "saliency_map.h"
#include "epic_standard_symbols.h"
#include "assert_throw.h"

#include <algorithm>
#include <cmath>
#include <sstream>

using std::exp;
using std::string;
using std::ostringstream;

const double Saliency_map::display_radius_c = 30.0;
const double Saliency_map::display_resolution_c = 0.5;

// a region covers its quadrants, numbered as these bits
enum Quadrant_e { Upper_right_q = 1, Upper_left_q = 2, Lower_left_q = 4, Lower_right_q = 8, All_q = 15 };

// regions have soft edges: per DVA, so that a place 1 DVA inside of the edge has 98% of the strength
static const double region_edge_slope_c = 4.0;
// regional cues are about what is away from the point of gaze: they have half their strength at this
// distance from it, and none at the point of gaze itself
static const double region_gaze_radius_c = 1.0;

// Gaussian with peak 1, given the squared distance from the peak
static double gaussian(double squared_distance, double full_width_at_half_maximum)
{
    return exp(-4. * std::log(2.) * squared_distance / (full_width_at_half_maximum * full_width_at_half_maximum));
}

static double sigmoid(double d)
{
    return 1. / (1. + exp(-region_edge_slope_c * d));
}

static int region_quadrants(const Symbol& region)
{
    if (region == Right_c)
        return Upper_right_q | Lower_right_q;
    if (region == Left_c)
        return Upper_left_q | Lower_left_q;
    if (region == Above_c)
        return Upper_right_q | Upper_left_q;
    if (region == Below_c)
        return Lower_right_q | Lower_left_q;
    if (region == Upper_Right_c)
        return Upper_right_q;
    if (region == Upper_Left_c)
        return Upper_left_q;
    if (region == Lower_Left_c)
        return Lower_left_q;
    if (region == Lower_Right_c)
        return Lower_right_q;
    if (region == Visual_Space_c)
        return All_q;
    return 0;
}

Saliency_map::Saliency_map(double cue_width_, double extra_cue_cost_, double region_strength_)
    : cue_width(cue_width_)
    , extra_cue_cost(extra_cue_cost_)
    , region_strength(region_strength_)
    , quadrants(0)
{
    Assert(cue_width > 0.);
    Assert(extra_cue_cost >= 0.);
    Assert(region_strength >= 0. && region_strength <= 1.);
}

/* Cues */

void Saliency_map::add_place_cue(const Symbol& name, GU::Point location, GU::Size size)
{
    Cue cue;
    cue.name = name;
    cue.location = location;
    cue.width = std::max((size.h + size.v) / 2., cue_width);
    cues.remove_if([&cue](const Cue& other) {
        return other.name == cue.name || GU::cartesian_distance(other.location, cue.location) <
                                             std::min(other.width, cue.width) / 4.;
    });
    cues.push_back(cue);
}

bool Saliency_map::add_regional_cue(const Symbol& region)
{
    int added = region_quadrants(region);
    quadrants |= added;
    return added != 0;
}

void Saliency_map::clear_cues()
{
    cues.clear();
    quadrants = 0;
}

/* Evaluation */

double Saliency_map::covered_share() const
{
    int n = 0;
    for (int q = Upper_right_q; q <= Lower_right_q; q <<= 1)
        if (quadrants & q)
            n++;
    return n / 4.;
}

// dx, dy are the offset from the point of gaze, +y up; value in [0, 1]
double Saliency_map::region_value(double dx, double dy) const
{
    double right = sigmoid(dx), up = sigmoid(dy);
    double inside = 0.;
    if (quadrants & Upper_right_q)
        inside += right * up;
    if (quadrants & Upper_left_q)
        inside += (1. - right) * up;
    if (quadrants & Lower_left_q)
        inside += (1. - right) * (1. - up);
    if (quadrants & Lower_right_q)
        inside += right * (1. - up);
    return inside * (1. - gaussian(dx * dx + dy * dy, 2. * region_gaze_radius_c));
}

double Saliency_map::value(GU::Point location, GU::Point eye_location) const
{
    double strongest = 0.;
    for (std::list<Cue>::const_iterator it = cues.begin(); it != cues.end(); ++it) {
        double dx = location.x - it->location.x;
        double dy = location.y - it->location.y;
        strongest = std::max(strongest, gaussian(dx * dx + dy * dy, it->width));
    }

    int n_cues = int(cues.size());
    // attending to everything is the same as attending to nothing
    if (quadrants != 0 && quadrants != All_q) {
        n_cues++;
        strongest = std::max(strongest, region_strength * (1. - covered_share()) *
                                            region_value(location.x - eye_location.x, location.y - eye_location.y));
    }
    if (n_cues > 1)
        strongest /= 1. + extra_cue_cost * (n_cues - 1);
    return strongest;
}

string Saliency_map::get_description() const
{
    ostringstream oss;
    oss << "cue width: " << cue_width << " DVA; cost of each extra cue: " << extra_cue_cost
        << "; region strength: " << region_strength;
    return oss.str();
}

string Saliency_map::describe_cues() const
{
    ostringstream oss;
    for (std::list<Cue>::const_iterator it = cues.begin(); it != cues.end(); ++it)
        oss << (it == cues.begin() ? "" : ", ") << it->name << " at " << it->location << " width " << it->width;
    if (quadrants != 0) {
        if (!cues.empty())
            oss << ", ";
        if (quadrants == All_q)
            oss << "the whole visual field (no effect)";
        else
            oss << "regions covering " << 100. * covered_share() << "% of the visual field";
    }
    string description = oss.str();
    return description.empty() ? "no cues" : description;
}
