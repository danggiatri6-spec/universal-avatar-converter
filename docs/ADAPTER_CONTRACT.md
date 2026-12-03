# Format Adapter Contract

Every adapter implements the common `FormatAdapter` interface and translates only between its native format and UAF.

## Required behavior

1. Declare a stable format ID and supported extensions.
2. Declare import and export support separately for each feature.
3. Validate source files before mutating the output document.
4. Return actionable errors; do not report success for partial or corrupt reads.
5. Record every approximation, unsupported feature and user-directed omission in a `ConversionReport`.
6. Preserve source provenance and namespaced native extensions where possible.
7. Avoid hidden defaults for units, axes, bind pose, UV selection or material assignment.
8. Do not call another format adapter directly.

## Feature support levels

- Unsupported: the adapter does not read/write this feature.
- Partial: only a documented subset is supported.
- Full: the adapter supports the declared feature contract, subject to documented constraints.

Import and export support are independent. An adapter may read a feature but be unable to write it back.

## Conversion findings

Every finding uses one disposition:
- Preserved: carried over without semantic change.
- Converted: transformed into an equivalent target representation.
- Approximated: target representation is not fully equivalent.
- Unsupported: target cannot represent the source feature.
- OmittedByUser: the user explicitly chose not to export it.

The application must display findings before or after export according to severity and allow the user to inspect affected feature paths.
