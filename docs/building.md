# Building Case West Recomp Forward

A build needs your own game package, and sibling checkouts of the patched recompilers and of
XenonLive ([patches/README.md](../patches/README.md)). After unpacking the game and generating `ppc/`
as [CLAUDE.md](../CLAUDE.md) says:

```
cmake -S runtime -B runtime/build -G Ninja
cmake --build runtime/build
./runtime/build/cw_runtime --smoke
```

- [Faster builds](build-speed.md): install `ccache`, and unchanged code is not compiled again.
- [Windows](windows-build.md): the build, on a Mac, Linux or Windows, and one command that builds
  every version on a Mac.
- [docs/backport-case-zero-forward.md](backport-case-zero-forward.md): what is planned for this
  version, and what is left out.
- [docs/gotchas.md](gotchas.md): where to start if you are porting a *different* Xbox 360 game
  with the same tools.
- [docs/xenia-capture-analysis.md](xenia-capture-analysis.md): the numbered findings about this
  game.
