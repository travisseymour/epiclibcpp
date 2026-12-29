//
//  visual_attention_processor.h
//  Attention Classes
//
//  Originally created by Michael Walton on 1/22/14.
//  Boosting version (0.4.0)
//
//  The Visual_attention_processor owns the map of where attention is, and uses it to shorten
//  the transduction delays of the properties of objects there:
//
//      delay = normal_delay * (1 - boost * strength of attention at the object)
//
//  so attended places are faster than normal, and nothing is ever slower than normal.
//  See saliency_map.h for how the strength depends on the number and kind of cues.
//
//  The Eye_processor only creates one of these when an Attention_boost parameter is given;
//  without it, attention has no effect on delays.
//

#ifndef VISUAL_ATTENTION_PROCESSOR_H
#define VISUAL_ATTENTION_PROCESSOR_H

#include "saliency_map.h"
#include "symbol.h"
#include "geometry.h"

#include <memory>
#include <string>

namespace GU = Geometry_Utilities;

class Human_processor;
class Visual_store_object;
struct Parameter_specification;

class Visual_attention_processor {
public:
    Visual_attention_processor(double boost_, double cue_width, double location_error_, double extra_cue_cost,
                               double region_strength, bool debug_);

    // parse an Attention_boost parameter specification:
    // <boost> <cue_width> <location_error> <extra_cue_cost> <region_strength> [Debug]
    static std::shared_ptr<Visual_attention_processor> create(const Parameter_specification& param_spec);

    // reset the per-run state (all cues and the remembered cue)
    void initialize();

    // rule commands
    // cue the location of a visual object, named by its psychological name; returns false if
    // the object is not in the visual perceptual store
    bool object_cue(Human_processor* human_ptr, const Symbol& psychological_name);
    // cue a known location, where nothing has to be visible; it is missed by location_error
    void location_cue(const Symbol& name, GU::Point location);
    // cue the last cued object or location again, at the same place; returns false if there was none
    bool cue_previous();
    // returns false if the region name is not recognized
    bool regional_cue(const Symbol& region);
    void clear_cues();

    // The boosted delay for a property of an object. The boost can't make it shorter than earliest,
    // because a property must not arrive before its object does.
    long delay(long normal_delay, long earliest, std::shared_ptr<Visual_store_object> obj_ptr,
               GU::Point eye_location) const;

    const Saliency_map& get_saliency_map() const { return saliency_map; }
    std::string get_description() const;

private:
    Saliency_map saliency_map;
    double boost;           // the largest share of a delay that attention can remove
    double location_error;  // DVA; standard deviation, horizontally and vertically
    bool debug;

    bool have_last_cue;
    Symbol last_cue_name;
    GU::Point last_cue_location;
    GU::Size last_cue_size;

    void place_cue(const Symbol& name, GU::Point location, GU::Size size);
    void show_cues(const std::string& action) const;
};

#endif
