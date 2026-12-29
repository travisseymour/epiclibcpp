# EPICLibCpp

> Python Module Interface for Dave Kieras's C++ version of epiclib.

<mark>NOTE</mark>: This is not 1:1 with DK's epiclib. Several tweaks were used to facilitate interop wth Python.

---

## Visual Attention

Rules can move covert attention, which speeds up the processing of objects at the attended place. Everything else is
processed at its normal speed.

```
(Eye Attention_boost <boost> <cue_width> <location_error> <extra_cue_cost> <region_strength> [Debug])
```

| Value | Meaning |
|---|---|
| `boost` | Largest share of a property's delay that attention removes, 0 to 1. With 0.7, a delay of 100 ms becomes 30 ms. |
| `cue_width` | Width of the attended place in degrees, where the boost is at half strength. Larger objects use their own size. |
| `location_error` | Standard deviation in degrees, horizontally and vertically, of where a `Location` cue ends up. 0 is exact. |
| `extra_cue_cost` | How much each additional cue weakens all of them: strength = 1 / (1 + cost × (cues − 1)). With 0 there is no cost, and with 1 the boost is split evenly. |
| `region_strength` | Strength of region cues, 0 to 1. It is multiplied by the share of the visual field that is *not* covered: 0.75 for a quarter, 0.5 for a half. |
| `Debug` | Optional. Shows the cues, and their effect on each delay, in the normal output. |

Without this parameter, `Attend_to` does nothing except for showing a warning.

| Action | Attends to |
|---|---|
| `(Attend_to Location NN)` | A `Named_location`. Nothing has to be visible there. |
| `(Attend_to Cue ?object)` | The place of an object that is currently in the visual perceptual store. |
| `(Attend_to Region Left)` | `Left`, `Right`, `Above`, `Below`, `Upper_Left`, `Upper_Right`, `Lower_Left`, or `Lower_Right` |
| `(Attend_to Previous)` | The last cued object or location again. |
| `(Attend_to Null)` | Nothing: removes all cues. |

- Cues stay until they are removed, so use `(Attend_to Null)` before moving attention somewhere else.
- Objects and locations stay in place when the eyes move. Regions are relative to the point of gaze, and don't boost what
  is being looked at.
- Several regions form one area and count as one cue. Attending to the whole field, with `Visual_Space` or with regions
  that cover it, is the same as attending to nothing.
- Where cues overlap, only the strongest one counts.
- Only property delays (`Text`, `Color`, `Shape`, ...) are boosted. When objects appear, and which properties are
  available at which distance, is not affected.
- A property never arrives before its object does (`Appear_disappear_transduction_time`).

> **Changed in 0.4.0**: `Attention_boost` replaces `Saliency_map`, which slowed down the places that were *not* attended.
> Rule files with a `Saliency_map` parameter no longer compile. Use version 0.3.0 for the old behavior.

---

## Dev Notes

This is the EPIC cognitive architecture C++ core library wrapped with pybind11 as the `epiclib` Python extension.

### Install

```bash
python -m pip install epiclibcpp
```

### Development

#### Releasing a New Version

1. Update the version in `pyproject.toml`:
   ```toml
   [project]
   version = "0.2.2"
   ```
2. Commit and push to `main`:
   ```bash
   git add pyproject.toml
   git commit -m "Bump version to 0.2.2"
   git push origin main
   ```
3. CI automatically builds wheels for Linux, macOS (Intel + ARM), and Windows for Python 3.11–3.15, and publishes them to **PyPI**.

#### Tagging (Optional)

Git tags are optional and serve as documentation for significant milestones:

```bash
git tag v0.2.2
git push origin v0.2.2
```

> Note: Tags do not control the version number. The version is always read from `pyproject.toml`.
> Check existing tags with `git tag -l "v*"`

### Example

```bash
python -m pip install -U epiclibcpp
python -c "import epiclibcpp.epiclib, importlib.metadata as m; print('epiclibcpp:', epiclibcpp, 'version:', m.version('epiclibcpp'))"
```

### Project Links

- [Homepage](https://github.com/travisseymour/epiclibcpp)
- [Issues](https://github.com/travisseymour/epiclibcpp/issues)
