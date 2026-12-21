---
doc_id: "DCV-INTR-001"
doc_title: "Ecosystem Integration"
doc_version: "0.3.0"
doc_date: "2026-12-21"
doc_status: "Released"
project: "dicom_viewer"
category: "INTR"
---

# Ecosystem Integration

## Position in kcenon Ecosystem

- **Tier:** 6 (Medical Applications & Bridges)
- **Lifecycle Status:** `active`
- **Role:** Headless DICOM rendering server and React web viewer providing 3D volume rendering, MPR, segmentation, quantitative measurement, and DICOM PACS integration.

## Dependencies

`dicom_viewer` directly requires `pacs_system` and transitively depends on the Core kcenon stack required by `pacs_system`.

| System | Requirement | Purpose |
|--------|-------------|---------|
| [pacs_system](https://github.com/kcenon/pacs_system) | Required | DICOM networking (C-ECHO, C-FIND, C-MOVE, C-STORE) and DICOM data model |
| [common_system](https://github.com/kcenon/common_system) | Transitive (via `pacs_system`) | Foundation interfaces (`IExecutor`, `ILogger`, `IMonitor`), `Result<T>`, event bus |
| [thread_system](https://github.com/kcenon/thread_system) | Transitive (via `pacs_system`) | Thread pools, DAG scheduling, and concurrent queues |
| [container_system](https://github.com/kcenon/container_system) | Transitive (via `pacs_system`) | Type-safe containers and DICOM data serialization |
| [logger_system](https://github.com/kcenon/logger_system) | Transitive (via `pacs_system`) | Async logging infrastructure |
| [network_system](https://github.com/kcenon/network_system) | Transitive (via `pacs_system`) | Zero-Asio C++20 TCP/TLS transport for DICOM networking |
| [monitoring_system](https://github.com/kcenon/monitoring_system) | Optional (via `pacs_system`) | Metrics collection and distributed tracing |
| [database_system](https://github.com/kcenon/database_system) | Optional (via `pacs_system`) | Multi-backend storage query builder |

## Dependent Systems & Interop Peers

`dicom_viewer` is a top-level Tier 6 medical imaging application with no downstream C++ library dependents.

| System | Relationship | Notes |
|--------|--------------|-------|
| [pacs_system](https://github.com/kcenon/pacs_system) | PACS peer & required dependency | Primary DICOM PACS server for study query, retrieval, and storage |
| [dcmtk-docker](https://github.com/kcenon/dcmtk-docker) | Integration test peer | Dockerized DCMTK PACS peer for C-ECHO/STORE/FIND/MOVE interoperability tests |

## All Ecosystem Systems

| Tier | System | Status | Description | Repository |
|------|--------|--------|-------------|------------|
| 0 | common_system | `active` | Foundation interfaces, `Result<T>`, DI, resilience | [Repo](https://github.com/kcenon/common_system) |
| 1 | thread_system | `active` | Thread pools, DAG scheduling, lock-free queues | [Repo](https://github.com/kcenon/thread_system) |
| 1 | container_system | `active` | Type-safe containers and serialization | [Repo](https://github.com/kcenon/container_system) |
| 2 | logger_system | `active` | Async logging, pluggable writers, encryption | [Repo](https://github.com/kcenon/logger_system) |
| 3 | monitoring_system | `active` | Metrics, distributed tracing, health monitoring | [Repo](https://github.com/kcenon/monitoring_system) |
| 3 | database_system | `active` | Multi-backend DAL (PostgreSQL, MySQL, SQLite, MongoDB, Redis) | [Repo](https://github.com/kcenon/database_system) |
| 4 | network_system | `active` | Zero-Asio C++20 networking (TCP/TLS, UDP/DTLS, QUIC, HTTP/1-3, WebSocket, gRPC) | [Repo](https://github.com/kcenon/network_system) |
| 5 | messaging_system | `experimental` | Pub/sub, request/reply, event streaming, pipelines | [Repo](https://github.com/kcenon/messaging_system) |
| 5 | file_trans_system | `active` | Chunk-based streaming file transfer with LZ4 & AES-256-GCM | [Repo](https://github.com/kcenon/file_trans_system) |
| 5 | pacs_system | `active` | Native C++20 DICOM PACS (DIMSE, DICOMweb, codecs, IHE) | [Repo](https://github.com/kcenon/pacs_system) |
| 6 | pacs_bridge | `active` | HIS/RIS HL7 v2 / FHIR R4 gateway for PACS | [Repo](https://github.com/kcenon/pacs_bridge) |
| 6 | **dicom_viewer** *(Current)* | `active` | Headless DICOM server + web viewer (3D/MPR, PACS integration) | [Repo](https://github.com/kcenon/dicom_viewer) |
| Infra | vcpkg-registry | `active` | Public vcpkg custom registry for Core 8 packages | [Repo](https://github.com/kcenon/vcpkg-registry) |
| Infra | dcmtk-docker | `active` | Dockerized DCMTK PACS integration test environment | [Repo](https://github.com/kcenon/dcmtk-docker) |

## Ecosystem Overview

See [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md) for the complete 14-repository dependency graph, version compatibility matrix, and vcpkg baseline guide.
