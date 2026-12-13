{
  description = "C++ modules development environment";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils }:
    flake-utils.lib.eachDefaultSystem (system:
      let
        pkgs = import nixpkgs { inherit system; };
        llvm = pkgs.llvmPackages_20;
      in
      {
        devShells.default = pkgs.mkShell {
          packages = with pkgs; [
            llvm.libcxxClang
            llvm.clang-tools
            llvm.lld
            cmake
            ninja
            zip
          ];

          shellHook = ''
            export CC=clang
            export CXX=clang++

            CLANG_RES_INC="$(clang++ -print-resource-dir)/include"
            LIBCXX_V1=$(nix-store -q --requisites "$(which clang++)" | grep -E 'libcxx.*-dev$' | head -n1)
            GLIBC_INC=$(nix-store -q --requisites "$(which clang++)" | grep -E 'glibc.*-dev$' | head -n1)

            EXTRA_FLAGS="-isystem $CLANG_RES_INC"
            [ -n "$LIBCXX_V1" ] && [ -d "$LIBCXX_V1/include/c++/v1" ] && EXTRA_FLAGS="-isystem $LIBCXX_V1/include/c++/v1 $EXTRA_FLAGS"
            [ -n "$GLIBC_INC" ] && [ -d "$GLIBC_INC/include" ] && EXTRA_FLAGS="$EXTRA_FLAGS -isystem $GLIBC_INC/include"

            export CXXFLAGS="$EXTRA_FLAGS $NIX_CFLAGS_COMPILE"
          '';
        };
      });
}