BUILD ?= build
JOBS ?= $(shell nproc 2>/dev/null || echo 2)
TEST_JOBS ?= $(JOBS)
CMAKE_FLAGS ?= -DCMAKE_BUILD_TYPE=Debug -DSALAMA_COVERAGE=ON
COVERAGE_MIN ?= 80

CXX_SOURCES := $(shell find src tests -name '*.cpp' -o -name '*.h' | sort)
TS_FILES := $(sort $(wildcard translations/harbour-salama*.ts))

.PHONY: all configure build test coverage fmt fmt-apply tidy qml-lint packaging-lint \
        harbour-check harbour-selftest sonar-selftest ci-selftest comment-lint sonar-reports lint check \
        translations clean

.DELETE_ON_ERROR:

all: build

configure: $(BUILD)/CMakeCache.txt

$(BUILD)/CMakeCache.txt: CMakeLists.txt src/CMakeLists.txt tests/CMakeLists.txt translations/CMakeLists.txt
	cmake -S . -B $(BUILD) $(CMAKE_FLAGS)

build: configure
	cmake --build $(BUILD) -j $(JOBS)

test: build
	cd $(BUILD) && ctest --output-on-failure -j $(TEST_JOBS) --timeout 120

coverage: test
	mkdir -p $(BUILD)/coverage
	gcovr --root . --object-directory $(BUILD) \
	      --filter 'src/' --exclude 'src/main\.cpp' \
	      --exclude-throw-branches --exclude-unreachable-branches \
	      --print-summary --fail-under-line $(COVERAGE_MIN) \
	      --sonarqube $(BUILD)/coverage/sonar-coverage.xml \
	      --xml $(BUILD)/coverage/cobertura.xml \
	      --html-details $(BUILD)/coverage/index.html
	python3 -m coverage run --data-file=$(BUILD)/coverage/python.data --include='ci/*' ci/no_comments_test.py
	python3 -m coverage xml --data-file=$(BUILD)/coverage/python.data -o $(BUILD)/coverage/python.xml

fmt:
	clang-format --dry-run --Werror $(CXX_SOURCES)

fmt-apply:
	clang-format -i $(CXX_SOURCES)

tidy: configure
	ci/clang-tidy.sh $(BUILD)

qml-lint:
	ci/qml-lint.sh

packaging-lint:
	ci/packaging-lint.sh

harbour-check:
	ci/harbour-check.sh

harbour-selftest:
	ci/harbour-check-selftest.sh

sonar-selftest:
	ci/sonar-report-selftest.sh

comment-lint:
	python3 ci/no_comments_test.py
	python3 ci/no_comments.py

ci-selftest:
	ci/apt-install-selftest.sh
	ci/changes-selftest.sh
	ci/core-backtraces-selftest.sh
	ci/configure-selftest.sh
	ci/verify-release-selftest.sh

sonar-reports: coverage
	@test -f $(BUILD)/compile_commands.json || { \
		echo "sonar-reports: no $(BUILD)/compile_commands.json" >&2; exit 1; }
	@test "$(BUILD)" = build || \
		echo "sonar-reports: BUILD is $(BUILD); sonar-project.properties names build/" >&2
	@echo "sonar-reports: $(BUILD)/coverage/sonar-coverage.xml and $(BUILD)/compile_commands.json"

lint: fmt comment-lint qml-lint packaging-lint harbour-check harbour-selftest sonar-selftest ci-selftest

check: lint build test coverage tidy
	@echo "check: all gates green"

LUPDATE_EXTENSIONS := cpp,h,qml

translations:
	lupdate -no-obsolete -locations none -extensions $(LUPDATE_EXTENSIONS) qml src -ts $(TS_FILES)

clean:
	rm -rf $(BUILD)
