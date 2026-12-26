# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

## [2.0.0-beta.1] - 2026-12-26

### Changed

- Align `dicom_viewer` with the unified ecosystem `2.0.0` baseline: add root `VERSION` (`2.0.0-beta.1`) as SSOT read by `CMakeLists.txt`, migrate `vcpkg.json` to `version-semver` (`2.0.0-beta.1`) without stale `openssl` `3.4.1` override, update runtime version strings, `Doxyfile`, and documentation, and add `.github/workflows/release.yml` pinned to `common_system@ddd690782e53f5a30f47fb80aa7818c6630547cd`.

### Security

- Harden ZIP and NRRD parsers: verify STORE CRC32, reject path traversal and duplicate central-directory entries, guard deflate expansion ratio and maximum file size, and add libFuzzer targets plus unit tests (#576, #577, #579).
- Add authentication checks to WebSocket viewport streaming connections (#564).
- Sanitize LDAP filter inputs against injection attacks (#563).
- Migrate JWT access token storage from localStorage to httpOnly cookies (#547, #557).
  Login, refresh, and logout endpoints now set `access_token` as an
  `HttpOnly; Secure; SameSite=Strict` cookie, eliminating XSS token theft.
  The client no longer stores the JWT in localStorage or sessionStorage.
  A CSRF double-submit cookie pattern (`csrf_token` cookie + `X-CSRF-Token`
  header) protects state-changing requests (POST/PUT/DELETE).
- Remove unauthenticated fallback when JWT validator is null (#546, #556).
  `JwtMiddleware` now returns HTTP 500 (fail-closed) instead of granting
  anonymous access when the validator pointer is not set. A startup guard
  in `main.cpp` prevents the server from launching without a valid
  JWT validator.
- Implement OIDC JWKS signature verification in `OidcAuthProvider::validateToken()` (#545, #555).
  Previously only performed structural JWT validation (decode + expiry check);
  now fetches the provider's JWKS endpoint, caches keys with configurable
  refresh interval (`jwksRefreshIntervalSeconds`), and cryptographically
  verifies RS256 signatures before accepting tokens.

### Added

- Add `MeasurementPanel` and series-level browsing in `PatientBrowser` for the React web client (#561, #566).
- Add SaMD certification readiness checklists (`docs/checklists/`) (#572).
- Add headless diagnostic soak CI workflow with blocking mode on scheduled runs (#576, #578).
- Add interleaved A/B performance benchmark workflow and migrate macOS CI runner from `macos-14` to `macos-15` (#575).
- Add `docs/ECOSYSTEM.md` and restore `Status: active` documentation alignment (#580).
- `GET /api/v1/auth/csrf-token` endpoint for obtaining a fresh CSRF token pair.
- `GET /api/v1/auth/me` endpoint for cookie-based session verification on
  page load.
- CSRF double-submit cookie validation in `JwtMiddleware` for POST/PUT/DELETE
  requests when the JWT is sourced from a cookie.
- 8 new unit tests covering cookie token extraction, cookie-over-Bearer
  priority, CSRF validation for state-changing methods, CSRF bypass for
  GET requests and Bearer auth.
- JWKS key cache with automatic background refresh (default: 3600 s).
- Rate-limited JWKS fetch to prevent abuse on cache miss.
- 13 new unit tests covering JWKS fetch, cache expiry, signature verification
  failures, algorithm mismatch, and key rotation scenarios.

### Changed

- `JwtMiddleware` resolves tokens from Cookie header first, falling back to
  `Authorization: Bearer` for non-browser API clients.
- Login response no longer includes `accessToken` in the JSON body; the token
  is delivered exclusively via `Set-Cookie`.
- CORS headers now include `X-CSRF-Token` in `Access-Control-Allow-Headers`
  and set `Access-Control-Allow-Credentials: true`.
- Client `httpClient` sends `credentials: 'include'` on all fetch requests
  and attaches `X-CSRF-Token` header for state-changing methods.
- `OidcAuthProvider` now requires `libcurl` at link time for HTTPS JWKS fetch.
- Build dependency: added `spdlog` for structured logging inside the auth module.
- CI test steps no longer use `continue-on-error`; test failures now block
  PR merges (#548). The `publish-unit-test-result-action` `fail_on` setting
  is restored to `"test failures"`.

### Fixed

- Fix `httpClient.request()` always calling `response.json()` for export
  endpoints that return binary data (PDF, DOCX, CSV). The client now branches
  on the `Content-Type` header, returning `response.blob()` for non-JSON
  responses (#549).
- Display CSV export errors in `ReportPanel` UI; previously only PDF/DOCX
  export errors were shown (#549).
- Fix DICOM echo latency assertion that failed on fast localhost connections
  where round-trip time is sub-millisecond (`EXPECT_GT` -> `EXPECT_GE`) (#548).
- Skip PDF generation tests (`ReportGeneratorTest`) when `wkhtmltopdf` is not
  installed, preventing hard failures on CI runners (#548).
- Fix JWT token tampering test that was a no-op due to base64url padding
  alignment; tamper now targets the middle of the signature portion (#548).
- Fix `find_library` calls for `openjp2`, `openjph`, and `charls` in
  `CMakeLists.txt` to search `PACS_SYSTEM_LIB_DIR` first (#548).
