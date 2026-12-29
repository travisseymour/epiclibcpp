//
//  saliency_map.h
//  Attention Classes
//
//  Originally created by Michael Walton on 1/15/14 as a grid (Matrix) based map.
//  Boosting version (0.4.0): the map holds how strongly attention boosts each place in the
//  visual field, from 0 (not attended: normal processing) to 1 (the full boost). Earlier versions
//  slowed down the places that were not attended.
//
//  Coordinates: all locations are EPIC visual-field coordinates in degrees of
//  visual angle (DVA), with +x to the right and +y UP.
//
//  Attention is limited, so the more there is to attend to, the weaker it is at each place:
//    - Place cues (objects and locations) are anchored in the visual field; they stay put when the
//      eye moves. A single place gets the full strength, 1, at its center.
//    - Regional cues are relative to the point of gaze (e.g. "Right" = right of fixation). All cued
//      regions together form one area. Its strength is region_strength * (1 - share of the visual
//      field that it covers), so a larger area gets less, and the whole field gets nothing.
//    - Each cue after the first weakens all of them: strength / (1 + extra_cue_cost * (n - 1)).
//      The regions together count as one cue.
//  Where cues overlap, only the strongest one counts, so they never add up to more than one cue.
//

#ifndef SALIENCY_MAP_H
#define SALIENCY_MAP_H

#include "geometry.h"
#include "symbol.h"

#include <list>
#include <string>

namespace GU = Geometry_Utilities;

class Saliency_map {
public:
    Saliency_map(double cue_width_, double extra_cue_cost_, double region_strength_);

    // cue manipulation
    // A place cue is a Gaussian whose full width at half maximum is the mean of the horizontal and
    // vertical size, but at least cue_width. It replaces any cue that has the same name, or that is
    // at practically the same place.
    void add_place_cue(const Symbol& name, GU::Point location, GU::Size size = GU::Size());
    // returns false if the region name is not recognized (and nothing is added)
    bool add_regional_cue(const Symbol& region);
    void clear_cues();

    // strength of attention at a location, in [0, 1]; locations are in visual-field coordinates (DVA)
    double value(GU::Point location, GU::Point eye_location) const;

    std::string get_description() const;
    std::string describe_cues() const;

    // the part of the map that is sampled for display
    static const double display_radius_c;
    static const double display_resolution_c;

private:
    struct Cue {
        Symbol name;
        GU::Point location;
        double width;  // full width at half maximum
    };

    double cue_width;
    double extra_cue_cost;
    double region_strength;

    std::list<Cue> cues;
    int quadrants;  // the cued regions, as a set of quadrant bits

    double covered_share() const;  // share of the visual field covered by the cued regions
    double region_value(double dx, double dy) const;
};

#endif
