//
//  visual_attention_processor.cpp
//  Attention Classes
//
//  Originally created by Michael Walton on 1/22/14.
//  Boosting version (0.4.0); see visual_attention_processor.h
//

#include "visual_attention_processor.h"

#include "parameter.h"
#include "human_processor.h"
#include "random_utilities.h"
#include "visual_perceptual_store.h"
#include "visual_store.h"
#include "output_tee_globals.h"

#include <algorithm>
#include <limits>
#include <sstream>

using std::string;
using std::ostringstream;
using std::istringstream;
using std::endl;

/* Parameter specification:
(Eye Attention_boost <boost> <cue_width> <location_error> <extra_cue_cost> <region_strength> [Debug])
*/
std::shared_ptr<Visual_attention_processor> Visual_attention_processor::create(
    const Parameter_specification& param_spec)
{
    istringstream iss(param_spec.specification);
    const double no_limit = std::numeric_limits<double>::infinity();

    auto read_value = [&](const string& name, double lowest, double highest, const string& requirement) {
        double value;
        if (!(iss >> value) || !(value >= lowest && value <= highest)) {
            string msg = "Attention_boost parameter: " + name + " must be " + requirement +
                         ". Expected <boost> <cue_width> <location_error> <extra_cue_cost> <region_strength> [Debug]";
            Parameter::throw_parameter_error(msg.c_str(), param_spec);
        }
        return value;
    };

    double boost = read_value("boost", 0., 1., "a number from 0 to 1");
    double cue_width = read_value("cue_width", std::numeric_limits<double>::min(), no_limit, "a positive number");
    double location_error = read_value("location_error", 0., no_limit, "a number that is not negative");
    double extra_cue_cost = read_value("extra_cue_cost", 0., no_limit, "a number that is not negative");
    double region_strength = read_value("region_strength", 0., 1., "a number from 0 to 1");

    bool debug = false;
    string word;
    if (iss >> word) {
        debug = word == "Debug";
        if (!debug || iss >> word)
            Parameter::throw_parameter_error(
                "Attention_boost parameter: only the word Debug can follow the five numbers", param_spec);
    }

    return std::make_shared<Visual_attention_processor>(boost, cue_width, location_error, extra_cue_cost,
                                                        region_strength, debug);
}

Visual_attention_processor::Visual_attention_processor(double boost_, double cue_width, double location_error_,
                                                       double extra_cue_cost, double region_strength, bool debug_)
    : saliency_map(cue_width, extra_cue_cost, region_strength)
    , boost(boost_)
    , location_error(location_error_)
    , debug(debug_)
    , have_last_cue(false)
{
}

void Visual_attention_processor::initialize()
{
    saliency_map.clear_cues();
    have_last_cue = false;
}

/* Rule commands */

void Visual_attention_processor::show_cues(const string& action) const
{
    if (debug && Normal_out)
        Normal_out << "Attention: " << action << "; now " << saliency_map.describe_cues() << endl;
}

void Visual_attention_processor::place_cue(const Symbol& name, GU::Point location, GU::Size size)
{
    last_cue_name = name;
    last_cue_location = location;
    last_cue_size = size;
    have_last_cue = true;
    saliency_map.add_place_cue(name, location, size);
}

bool Visual_attention_processor::object_cue(Human_processor* human_ptr, const Symbol& psychological_name)
{
    Visual_perceptual_store* vis_percept_ptr = human_ptr->get_Visual_perceptual_store_ptr();
    if (!vis_percept_ptr->is_present(psychological_name))
        return false;
    std::shared_ptr<Visual_store_object> percept_ptr = vis_percept_ptr->get_object_ptr(psychological_name);
    place_cue(psychological_name, percept_ptr->get_location(), percept_ptr->get_size());
    show_cues("cue object " + psychological_name.str());
    return true;
}

void Visual_attention_processor::location_cue(const Symbol& name, GU::Point location)
{
    if (location_error > 0.) {
        location.x = normal_random_variable(location.x, location_error);
        location.y = normal_random_variable(location.y, location_error);
    }
    place_cue(name, location, GU::Size());
    show_cues("cue location " + name.str());
}

bool Visual_attention_processor::cue_previous()
{
    if (!have_last_cue)
        return false;
    saliency_map.add_place_cue(last_cue_name, last_cue_location, last_cue_size);
    show_cues("cue previous");
    return true;
}

bool Visual_attention_processor::regional_cue(const Symbol& region)
{
    bool ok = saliency_map.add_regional_cue(region);
    if (ok)
        show_cues("cue region " + region.str());
    return ok;
}

void Visual_attention_processor::clear_cues()
{
    saliency_map.clear_cues();
    show_cues("cues cleared");
}

/* Delay */

long Visual_attention_processor::delay(long normal_delay, long earliest,
                                       std::shared_ptr<Visual_store_object> obj_ptr, GU::Point eye_location) const
{
    GU::Point obj_location = obj_ptr->get_location();
    double strength = saliency_map.value(obj_location, eye_location);
    long result = long(normal_delay * (1. - boost * strength) + 0.5);
    result = std::max(result, std::min(normal_delay, earliest));
    if (debug && Normal_out)
        Normal_out << "Attention: object at " << obj_location << " eye at " << eye_location << " strength "
                   << strength << " delay " << normal_delay << " -> " << result << endl;
    return result;
}

string Visual_attention_processor::get_description() const
{
    ostringstream oss;
    oss << "largest boost: " << boost << "; location error: " << location_error << " DVA; "
        << saliency_map.get_description();
    if (debug)
        oss << "; debug output on";
    return oss.str();
}
