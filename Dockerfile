FROM alpine:3.17
ARG BUILD_TYPE=minsize
ARG BUILD_OPTS=""
WORKDIR /src
RUN apk add --no-cache meson gcc g++ musl-dev gtest-dev gcovr zip libunwind-dev libunwind-static xz-dev xz-static doxygen graphviz ttf-liberation clang-extra-tools
ADD . .
RUN meson setup --buildtype ${BUILD_TYPE} build/${BUILD_TYPE} 
RUN meson compile -C build/${BUILD_TYPE}
RUN meson test -C build/${BUILD_TYPE}
