# Frame Phase Scheduler

An integer-based frame scheduler developed for the
native Game Boy Color adaptation.

## Features

- 50 Hz simulation scheduling.
- 59.7275 Hz display synchronization.
- Integer-only interpolation.
- Camera-relative positioning.
- Teleport protection.
- No external dependencies.

The host test verifies 32,768 display frames
and 27,431 simulation ticks.

## Run tests

From the repository root:

    ./run-tests.sh

## License

MIT License. See [LICENSE](LICENSE).
