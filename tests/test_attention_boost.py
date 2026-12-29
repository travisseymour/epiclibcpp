"""
Tests of attention: the Attention_boost parameter and the Attend_to actions.

A small device shows objects, and a small model cues places before that. The Debug option of the
parameter prints how strong attention is at each object, and what that does to its delays.
"""

import re

import pytest

PLACES = {"NN": (0, 12), "NE": (8, 8), "EE": (12, 0), "SW": (-8, -8), "SS": (0, -12), "Near_NN": (0.2, 12), "Center": (0, 0)}

RULES = """
(Define Initial_memory_contents (Goal Do Task) (Step Cue Places))
(Define Parameters
    (Eye Availability Text Zone 100 {zone})
    {parameter})
{locations}
(Cue_places
If ((Goal Do Task) (Step Cue Places) {condition})
Then ({actions} (Delete (Step Cue Places)) (Add (Step Wait Stimulus))))
(See_stimulus
If ((Goal Do Task) (Step Wait Stimulus) (Visual ?object {trigger}))
Then ((Delete (Step Wait Stimulus)) (Add (Step Saw Stimulus)) {later}))
"""

BOOST = "0.7 2 0 0 0.6"
LOOK = "(Send_to_motor Ocular Perform Move ?object)"


@pytest.fixture
def run(tmp_path):
    from epiclibcpp.epiclib import Coordinator, Device_base, Model, Symbol
    from epiclibcpp.epiclib import geometric_utilities as gu
    from epiclibcpp.epiclib.output_tee_globals import Exception_out, Normal_out
    from epiclibcpp.epiclib.pps_globals import PPS_out

    class Stream:
        def __init__(self):
            self.text = ""

        def write(self, text):
            self.text += text

        def flush(self): ...

    class Device(Device_base):
        shown = {}
        first = None
        looks = 0

        def handle_Start_event(self):
            if self.first:
                self.show("First", self.first)
            self.schedule_delay_event(1000)

        def handle_Delay_event(self, *args):
            for name, place in self.shown.items():
                self.show(name, place)

        def show(self, name, place):
            self.make_visual_object_appear(Symbol(name), gu.Point(*place), gu.Size(1, 1))
            self.set_visual_object_property(Symbol(name), Symbol("Text"), Symbol("X"))

        def handle_Stop_event(self): ...

        def handle_Eyemovement_Start_event(self, target_name, new_location):
            self.looks += 1

    keep = []
    stream = Stream()
    tees = (Normal_out, PPS_out, Exception_out)
    for tee in tees:
        tee.add_py_stream(stream)

    def _run(actions="", shown=("NN",), parameter=f"(Eye Attention_boost {BOOST} Debug)", first=None, later="", trigger="Text X", zone=60, seed=1):
        """Returns the strength of attention at each shown place, and the delay of its text."""
        stream.text = ""
        keep.clear()
        _run.model = None
        Coordinator.get_instance().reset()  # otherwise, earlier models would run too
        device = Device("Device", Normal_out)
        device.shown = {place: PLACES[place] for place in shown}
        device.first = PLACES[first] if first else None
        model = Model(device)
        keep.append((device, model))
        path = tmp_path / "rules.prs"
        locations = "\n".join(f"(Define Named_location {name} {x}. {y}.)" if isinstance(x, int) else f"(Define Named_location {name} {x} {y}.)" for name, (x, y) in PLACES.items())
        condition = "(Visual ?first Text X)" if first else ""
        path.write_text(RULES.format(parameter=parameter, locations=locations, actions=actions, condition=condition, later=later, trigger=trigger, zone=zone))
        model.set_prs_filename(str(path))
        model.set_random_number_generator_seed(seed)
        model.interconnect_device_and_human()
        assert model.compile(), stream.text
        model.initialize()
        Coordinator.get_instance().run_for(3000)
        _run.output, _run.model, _run.looks = stream.text, model, device.looks
        found = {}
        for x, y, strength, normal, delay in re.findall(
            r"object at Point\((\S+), (\S+)\) eye at .* strength (\S+) delay (\d+) -> (\d+)", stream.text
        ):
            if normal == "100":  # text
                found[float(x), float(y)] = (float(strength), int(delay))
        return [found.get(PLACES[place]) for place in shown]

    yield _run
    keep.clear()
    _run.model = None
    Coordinator.get_instance().reset()
    for tee in tees:
        tee.remove_py_stream(stream)


def test_cued_location_is_boosted_and_others_are_normal(run):
    cued, other = run("(Attend_to Location NN)", ["NN", "SS"])
    assert cued == (1, 30)
    assert other[0] < 1e-6 and other[1] == 100


def test_without_cues_everything_is_normal(run):
    assert run("", ["NN", "Center"]) == [(0, 100), (0, 100)]


def test_null_removes_cues(run):
    assert run("(Attend_to Location NN) (Attend_to Region Left) (Attend_to Null)", ["NN", "SW"]) == [(0, 100), (0, 100)]


@pytest.mark.parametrize("cost, delays", [("0", [30, 30]), ("1", [65, 65]), ("0.5", [53, 53])])
def test_each_extra_cue_weakens_all_of_them(run, cost, delays):
    parameter = f"(Eye Attention_boost 0.7 2 0 {cost} 0.6 Debug)"
    found = run("(Attend_to Location NN) (Attend_to Location SS)", ["NN", "SS"], parameter)
    assert [delay for _, delay in found] == delays


def test_cueing_the_same_place_again_changes_nothing(run):
    parameter = "(Eye Attention_boost 0.7 2 0 1 0.6 Debug)"
    assert run("(Attend_to Location NN) (Attend_to Location NN) (Attend_to Previous)", ["NN"], parameter) == [(1, 30)]
    strength, _ = run("(Attend_to Location NN) (Attend_to Location Near_NN)", ["NN"], parameter)[0]
    assert strength > 0.95


def test_larger_regions_are_weaker(run):
    def strength(*regions):
        return run(" ".join(f"(Attend_to Region {region})" for region in regions), ["NE"])[0][0]

    quarter, half, three_quarters = strength("Upper_Right"), strength("Above"), strength("Above", "Right")
    assert quarter == pytest.approx(0.6 * 0.75, abs=1e-3)
    assert half == pytest.approx(0.6 * 0.5, abs=1e-3)
    assert three_quarters == pytest.approx(0.6 * 0.25, abs=1e-3)


@pytest.mark.parametrize("regions", [["Visual_Space"], ["Left", "Right"], ["Upper_Left", "Upper_Right", "Below"]])
def test_attending_to_everything_is_attending_to_nothing(run, regions):
    actions = " ".join(f"(Attend_to Region {region})" for region in regions)
    assert run(actions, ["NN", "SW"]) == [(0, 100), (0, 100)]
    # not even as an extra cue
    parameter = "(Eye Attention_boost 0.7 2 0 1 0.6 Debug)"
    assert run(actions + "(Attend_to Location NN)", ["NN", "SW"], parameter)[0] == (1, 30)


@pytest.mark.parametrize(
    "region, inside, outside",
    [("Left", "SW", "EE"), ("Right", "EE", "SW"), ("Above", "NN", "SS"), ("Below", "SS", "NN"),
     ("Upper_Right", "NE", "SW"), ("Lower_Left", "SW", "NE")],
)  # fmt: skip
def test_regions_cover_the_right_side(run, region, inside, outside):
    found = run(f"(Attend_to Region {region})", [inside, outside, "Center"])
    assert found[0][0] > 0.29
    assert found[1][0] < 1e-3
    assert found[2][0] == 0  # not the point of gaze


def test_location_cue_works_after_the_eye_has_moved_to_the_stimulus(run):
    # the text can only be read when looking at it
    look = dict(later=LOOK, trigger="Detection Onset", zone=3)
    assert run("(Attend_to Location NN)", ["NN"], **look) == [(1, 30)]
    gaze = re.findall(r"object at Point\(0, 12\) eye at Point\((\S+), (\S+)\) strength 1 delay 100", run.output)
    assert len(gaze) == 1 and float(gaze[0][1]) > 9

    strength, delay = run("(Attend_to Location SS)", ["NN"], **look)[0]
    assert strength < 1e-6 and delay == 100


def test_object_cue(run):
    assert run("(Attend_to Cue ?first)", ["Near_NN", "SS"], first="NN")[0][0] > 0.95
    assert run("(Attend_to Cue Something)", ["NN"]) == [(0, 100)]
    assert "ignored because the object is not in the visual perceptual store" in run.output


def test_location_error(run):
    parameter = "(Eye Attention_boost 0.7 2 1 0 0.6 Debug)"
    strengths = [run("(Attend_to Location NN)", ["NN"], parameter, seed=seed)[0][0] for seed in range(1, 21)]
    assert len(set(strengths)) == 20
    assert 0.2 < sum(strengths) / 20 < 0.6  # expected: 0.41


def test_text_does_not_arrive_before_the_object(run):
    # objects take 20 ms to appear; without a limit, text would arrive first and stop the run
    parameter = "(Eye Attention_boost 1 2 0 0 0.6 Debug)"
    assert run("(Attend_to Location NN)", ["NN"], parameter, later=LOOK) == [(1, 21)]
    # the text was usable: the model looked at the stimulus
    assert run.looks == 1


def test_map_for_display(run):
    run("(Attend_to Location NN)")
    values = run.model.get_combined_saliency_map_data()
    spacing, n = run.model.get_saliency_map_angular_resolution(), run.model.get_saliency_map_size()
    assert len(values) == len(values[0]) == n
    top = max((value, row, column) for row, line in enumerate(values) for column, value in enumerate(line))
    assert top == (1, n // 2 + 12 / spacing, n // 2)

    run("(Attend_to Location NN)", parameter="")
    assert run.model.get_combined_saliency_map_data() == []
    assert "ignored because no Attention_boost parameter was specified" in run.output


@pytest.mark.parametrize(
    "parameter, message",
    [
        ("Saliency_map Complex_Gaussian 1 30 2 14", "was replaced by Attention_boost"),
        ("Attention_boost 1.5 2 0 0 0.6", "boost must be a number from 0 to 1"),
        ("Attention_boost 0.7 0 0 0 0.6", "cue_width must be a positive number"),
        ("Attention_boost 0.7 2 0 -1 0.6", "extra_cue_cost must be"),
        ("Attention_boost 0.7 2 0 0", "region_strength must be"),
        ("Attention_boost 0.7 2 0 0 0.6 7", "only the word Debug"),
    ],
)
def test_wrong_parameters(run, parameter, message):
    with pytest.raises(Exception) as error:
        run(parameter=f"(Eye {parameter})")
    assert message in str(error.value)


def test_unknown_names(run):
    with pytest.raises(Exception, match="must be the name of a Named_location"):
        run("(Attend_to Location Nowhere)")
    with pytest.raises(Exception, match="Unknown region"):
        run("(Attend_to Region Nowhere)")
