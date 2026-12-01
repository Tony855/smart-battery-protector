# Implementation Batch 51 — backend readiness and telemetry envelope

Date: 2026-12-01

## Scope
Review the backend health-probe lifecycle and align the API/database telemetry envelope with the firmware's configured software range. Work remains isolated to the existing PR #10 branch.

## Changes on this branch
- PostgreSQL readiness probe uses the same TLS-enforcing connection factory and closes its connection in a `finally` block after success or failure.
- Redis readiness is checked because Redis is required for request rate limiting and device nonce replay protection. Readiness fails closed if either dependency is unavailable.
- Migration 010 changes the database telemetry current constraint from ±1000 A to ±2000 A and validates the new constraint. The Pydantic model and OpenAPI schema use the same range.
- The migration does not approve a 2 kA hardware design, current shunt, conductor, contactor, fuse or DC breaking rating.

## Validation
- Backend PR workflow run: 46563471276, commit `dedc855d89f102f0d41799263fe7569fa803cec2`.
- 89 tests passed, including PostgreSQL migration integration coverage.
- Strict `pip-audit` passed.
- OpenAPI YAML validation passed.
- Docker API image build passed.
- One non-failing Starlette/httpx TestClient deprecation warning remains.

## Remaining issues
- PR #10 remains draft/open and was not merged.
- The PR base SHA still reports the older audit-branch base; GitHub mergeability is not yet confirmed against the latest audit-branch head.
- Migration 010 has not been applied to any production database.
- The ±2000 A value is a software telemetry envelope only; actual current ratings remain unapproved.
- No device hardware, HIL, vehicle, OTA, encryption or eFuse verification is claimed.
