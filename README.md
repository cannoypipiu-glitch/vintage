# Vintage Sampler (FL Studio VST3)

Vintage sampler emulation. Center knob selects the sampler; the faders adjust it.

- Knob: SP1200, S950, MPC60, SP404, EMAX, DR-660 (Boss), S612 (Akai), DEFAULT (loads bits + sample rate preset)
- Left faders: bit depth, sample rate
- Right faders: low pass (SSM2044-style 4-pole OTA ladder), high pass
- Left display: selected sampler. Right display: filter amount (%) of the last filter fader moved

## Build
```
cmake -B build
cmake --build build --config Release
```
VST3 ends up in `build/VintageSampler_artefacts/Release/VST3/`. Copy to `C:\Program Files\Common Files\VST3`.

## Build via GitHub Actions
Every push runs `.github/workflows/build.yml` on a Windows runner. Download the VST3 from the run's **Artifacts**.
To publish a release: `git tag v0.1.0 && git push origin v0.1.0` (the zip is attached to the Release automatically).
