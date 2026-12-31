# DICOM Viewer

**Status: active** | **Source version:** 2.0.0-beta.1 (no tagged release published yet)

> 헤드리스 C++23 CT/MRI 3D 렌더링 서버 & React 웹 클라이언트 ([BSD-3-Clause](LICENSE))

[![CI](https://github.com/kcenon/dicom_viewer/actions/workflows/ci.yml/badge.svg)](https://github.com/kcenon/dicom_viewer/actions/workflows/ci.yml)
[![Pages](https://github.com/kcenon/dicom_viewer/actions/workflows/pages.yml/badge.svg)](https://github.com/kcenon/dicom_viewer/actions/workflows/pages.yml)

> **Language:** [English](README.md) | **한국어**

## 개요

**DICOM Viewer**는 영상의학과 전문의와 의료 영상 연구자를 위한 의료 영상 뷰어입니다. CT/MRI 3D 볼륨 렌더링, MPR(Multi-Planar Reconstruction), 세그멘테이션, 4D Flow MRI, 심장 CT/MRI 및 2D 뷰잉을 지원하며, 헤드리스 C++23 렌더링 서버(`server/`, Crow `v1.3.5` REST + WebSocket v2 over standalone Asio `asio-1-30-2`)와 브라우저 기반 React `18.3.1` / TypeScript `5.9.3` / Vite `8.4.2` 웹 클라이언트(`client/`)로 구성됩니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/diagrams/architecture-layers-dark.svg">
  <img src="docs/assets/diagrams/architecture-layers.svg" alt="dicom_viewer 4계층 서버-클라이언트 아키텍처">
</picture>

## 주요 기능

- **CT/MRI 3D 시각화**: 오프스크린 GPU 가속 Ray Casting 볼륨 렌더링(CPU 폴백 지원), `vtkFlyingEdges3D` 표면 렌더링(STL/OBJ/PLY), Axial/Coronal/Sagittal + Oblique MPR 동기화, 볼륨 클리핑 및 프리셋.
- **세그멘테이션 및 전처리**: Otsu, Region Growing, Confidence Connected, Level Set, Watershed, 수동 브러시/다각형/LiveWire, 형태학 후처리, Gaussian/이방성 확산/N4 바이어스 보정.
- **측정 및 정량 분석**: 2점 거리, 각도, Cobb 각도, ROI 면적/통계/히스토그램, 분할 체적, 표면적, 구형도, 무게중심.
- **4D Flow MRI 및 심장 영상 분석**: 벤더별(Siemens/Philips/GE) 4D Flow 파싱 및 VENC 스케일링, 위상/와전류 보정, 유선/경로선, WSS/OSI/TKE 혈류역학, ECG 게이팅 위상 분리, 관상동맥 CTA CPR/협착률, Agatston 칼슘 스코어, Cine MRI.
- **Enhanced DICOM 및 2D 뷰잉**: 멀티프레임 Enhanced CT/MR IOD 파싱 및 Window/Level, 확대/축소/팬/회전/반전, 그리드 비교.
- **PACS 연동**: [pacs_system](https://github.com/kcenon/pacs_system) 기반 C-ECHO, C-FIND, C-MOVE, C-STORE SCP 및 `nlohmann::json` 기반 설정 저장.
- **내보내기 및 프로젝트 관리**: NRRD/DICOM, STL/OBJ/PLY 메시, JSON/CSV/DICOM SR 측정 결과, AVI/MP4/MOV 동영상, MATLAB `.mat`/EnSight Gold, PDF/HTML 리포트, ZIP 기반 `.flo` 프로젝트 파일.

## 기술 스택 및 지원 환경

| 구성 요소 | 기술 | 버전 / 비고 |
|-----------|------|-------------|
| **백엔드** | C++23 + CMake | AppleClang 15+, GCC 13+, MSVC 2022+; CMake 3.20+ |
| **서버 API** | Crow + standalone Asio | Crow `v1.3.5` + `asio-1-30-2` (REST + WebSocket v2) |
| **웹 클라이언트** | React + TypeScript + Vite | React `18.3.1`, TypeScript `5.9.3`, Vite `8.4.2` (`client/`) |
| **영상 처리 / 렌더링** | ITK 5.4+, VTK 9.3+, GDCM | 오프스크린 GPU/CPU 렌더링 및 DICOM I/O |
| **DICOM 네트워크** | [pacs_system](https://github.com/kcenon/pacs_system) | kcenon 에코시스템 (Tier 5) |
| **보안 및 저장소** | OpenSSL 3.x (`3.4.1`), ZLIB, jwt-cpp | 선택: libcurl (JWKS), hiredis (Redis), libpq (PostgreSQL), libldap |
| **지원 OS** | macOS 14.0+ (Sonoma), Ubuntu 20.04+, Windows 10+ (64-bit) | macOS 최소 타깃 `CMAKE_OSX_DEPLOYMENT_TARGET=14.0` |

**지원 DICOM Transfer Syntax:** Implicit/Explicit VR Little Endian, JPEG Baseline, JPEG Lossless, JPEG 2000, JPEG-LS, RLE Lossless.

## 시작하기

### 빠른 시작 (C++ 렌더링 서버)

```bash
git clone https://github.com/kcenon/dicom_viewer.git
cd dicom_viewer
./setup.sh        # 시스템 의존성 설치 + 에코시스템 클론 + pacs_system 빌드
./build.sh --test # 구성, 빌드 및 테스트 실행
```

#### 수동 의존성 설치

```bash
# macOS (Homebrew)
brew install vtk itk gdcm fftw spdlog fmt nlohmann-json openssl@3 googletest expat

# Ubuntu / Debian
sudo apt-get install -y libvtk9-dev libinsighttoolkit5-dev libgdcm-dev \
  libfftw3-dev libspdlog-dev libfmt-dev nlohmann-json3-dev \
  libssl-dev zlib1g-dev libgtest-dev libexpat1-dev
```

상위 디렉터리에 kcenon 에코시스템 저장소(`common_system`, `container_system`, `thread_system`, `logger_system`, `network_system`, `pacs_system`)를 클론하고 `pacs_system`을 먼저 빌드한 뒤 `dicom_viewer`를 빌드합니다:

```bash
cmake -S ../pacs_system -B ../pacs_system/build -DCMAKE_BUILD_TYPE=Release \
  -DPACS_BUILD_TESTS=OFF -DPACS_BUILD_EXAMPLES=OFF \
  -DPACS_BUILD_BENCHMARKS=OFF -DPACS_BUILD_SAMPLES=OFF \
  -DPACS_WARNINGS_AS_ERRORS=OFF
cmake --build ../pacs_system/build --config Release --parallel

./build.sh --test
```

| 스크립트 / 옵션 | 용도 |
|-----------------|------|
| `./setup.sh` | 원커맨드 환경 구성 (의존성 + 에코시스템 + `pacs_system` 빌드) |
| `./build.sh` / `--debug` / `--clean` / `--test` | `dicom_viewer` 빌드 및 테스트 실행 |
| `-DBUILD_TESTS=ON\|OFF` | 유닛/통합 테스트 빌드 (기본값: `ON`) |

### 헤드리스 서버 실행

```bash
# CLI 옵션 직접 지정
./build/bin/dicom_viewer --port 8080 --ws-port 8081

# 배포 설정 파일 사용 (CLI 옵션보다 우선)
./build/bin/dicom_viewer --config /etc/dicom_viewer/deployment.yaml
```

> **보안 / TLS 기본값 안내:** `CMakeLists.txt`는 기본적으로 `CROW_ENABLE_SSL=OFF`로 빌드하므로 C++ 서버는 수신 포트에서 평문 HTTP 및 WebSocket으로 통신합니다. 비-루프백 배포에서는 서버를 내부 네트워크에만 바인딩하고 앞단 리버스 프록시에서 TLS를 종단하세요(`docker-compose.yml` 및 `server/nginx/nginx.conf` 참조).

### 웹 클라이언트 (`/client`)

npm과 잠금 파일의 Vite가 지원하는 Node.js 버전(`^20.19.0 || >=22.12.0`)을 사용합니다.

```bash
cd client
npm ci --ignore-scripts
npm run dev        # Vite 개발 서버 실행 (C++ 백엔드로 API/WS 프록시)
npm run typecheck  # 앱과 Vite 설정의 타입 검사
npm run build      # 프로덕션 번들 빌드 (dist/)
```

### Docker Compose 스택

`docker-compose.yml`은 GPU 지원 C++ 렌더링 서버, React SPA 클라이언트, nginx TLS 리버스 프록시, Redis 7 세션 저장소, PostgreSQL 16 감사 로그 DB를 함께 구성합니다:

```bash
cp .env.example .env
# ./certs/ 경로에 TLS 인증서(cert.pem, key.pem) 배치
docker compose up --build -d
```

## 에코시스템 통합

DICOM Viewer는 14개 저장소로 구성된 [kcenon](https://github.com/kcenon) 에코시스템의 **Tier 6** 애플리케이션입니다. `pacs_system`과 전이적 Core 스택(`common_system`, `container_system`, `thread_system`, `logger_system`, `network_system`)을 필수로 사용하며, `pacs_system`을 통해 `monitoring_system` 및 `database_system`을 선택적으로 연동합니다. PACS 연동 및 상호운용성 테스트 대상은 `pacs_system`과 `dcmtk-docker`입니다.

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="docs/assets/diagrams/ecosystem-self-dark.svg">
  <img src="docs/assets/diagrams/ecosystem-self.svg" alt="kcenon 에코시스템 토폴로지 (dicom_viewer 강조)">
</picture>

자세한 의존성 매트릭스는 [docs/ECOSYSTEM.md](docs/ECOSYSTEM.md), 전체 14개 저장소 개요는 [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md)를 참조하세요.

## 성능 및 벤치마크

측정된 `macos-15` Release CI A/B 벤치마크 중앙값(`performance_benchmark_test`, `rendering_benchmark_test`), 전체 CTest 통과 매트릭스 및 새니타이저 하네스 검증 결과는 [docs/BENCHMARKS.kr.md](docs/BENCHMARKS.kr.md), [docs/performance/BASELINE.kr.md](docs/performance/BASELINE.kr.md) 및 [benchmarks/README.md](benchmarks/README.md)에 기록되어 있습니다.

## 프로젝트 구조

```
dicom_viewer/
├── setup.sh / setup.ps1            # 환경 부트스트랩 스크립트
├── build.sh / build.ps1            # 빌드 및 테스트 스크립트
├── docker-compose.yml              # 컨테이너 스택 (server + client + nginx + Redis + PostgreSQL)
├── config/                         # deployment.yaml 설정 템플릿
├── include/
│   ├── core/                       # DICOM 로더, 시리즈 빌더, HU 및 ITK↔VTK 변환
│   └── services/                   # 렌더링, 세그멘테이션, 측정, PACS, Flow, 심장, 인증, 저장소, 설정
├── src/                            # 코어 + 13개 정적 서비스 라이브러리 (총 14개 정적 라이브러리)
├── server/                         # 헤드리스 C++ REST/WebSocket 서버 (main.cpp + 12개 api/*.cpp)
├── client/                         # React 18.3.1 + TypeScript 5.9.3 + Vite 8.4.2 웹 프론트엔드
├── tests/ / fuzz/ / benchmarks/    # 유닛, 통합, libFuzzer 및 벤치마크 스위트
├── docs/                           # 아키텍처, PRD, SRS, SDS, 체크리스트, 참조 문서, SSOT 색인
└── LICENSE                         # BSD 3-Clause 라이선스
```

## 문서

| 문서 | 설명 |
|------|------|
| [문서 색인 (SSOT)](docs/README.md) | 전체 문서 SSOT 색인 및 메타데이터 카탈로그 (`DCV-*`) |
| [아키텍처](docs/ARCHITECTURE.kr.md) | 시스템 아키텍처, CMake 타깃, 데이터 파이프라인 및 React 계층 구조 |
| [벤치마크](docs/BENCHMARKS.kr.md) / [기준선](docs/performance/BASELINE.kr.md) | CI A/B 벤치마크 요약 및 최적화 기준선 |
| [PRD](docs/PRD.kr.md) / [SRS](docs/SRS.kr.md) / [SDS](docs/SDS.kr.md) | 제품, 소프트웨어 요구사항 및 설계 명세서 |
| [SaMD 체크리스트 (영문)](docs/checklists/README.md) | IEC 62304 / ISO 14971 / 사이버보안 / MFDS 인증 준비 체크리스트 |
| [에코시스템 통합](docs/ECOSYSTEM.md) | 14개 저장소 kcenon 에코시스템 내 위치 및 의존성 매트릭스 |
| [기술 참조](docs/reference/README.kr.md) | ITK, VTK, pacs_system 및 원격 시각화 참조 문서 |
| [변경 이력](CHANGELOG.md) | 미릴리스 변경 사항 및 보안 강화 이력 |

## 관련 프로젝트

- [pacs_system](https://github.com/kcenon/pacs_system) - DICOM 처리 및 PACS 서비스 (kcenon 에코시스템)
- [dcmtk-docker](https://github.com/kcenon/dcmtk-docker) - Docker 기반 DCMTK PACS 통합 테스트 피어 (kcenon 에코시스템)
- [kcenon Ecosystem Overview](https://github.com/kcenon/common_system/blob/main/docs/ECOSYSTEM_OVERVIEW.md) - 14개 저장소 kcenon 에코시스템 허브
- [3D Slicer](https://www.slicer.org/) | [MITK](https://www.mitk.org/)

## 라이선스

BSD 3-Clause License - 자세한 내용은 [LICENSE](LICENSE) 파일을 참조하세요.
