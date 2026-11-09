# Spine 2.1 binary reader

Based on https://github.com/semgilo/spine-runtime-binary-c (original source retained in vendor/spine-runtime-binary-c).
Reference format: official EsotericSoftware/spine-runtimes tag 2.1.25, SkeletonBinary.java.
Runtime C source in vendor/spine21 is copied from that official tag (commit 142e770e5b4b42395a3a0a68ff3c8a21ba2774eb); retain its embedded license notices.

Local fixes: consume nonessential image path, bone colors, mesh edges and dimensions; adapt additive blending to 2.1 C API; fix additional-skin iteration; free temporary strings; decode zigzag event integers; use unsigned shifts for binary integers.

This loader is a legacy prototype for the selected local 2.1.27 asset, not a hardened parser for arbitrary/untrusted binary files. Its original fixed-size timeline/string tables and incomplete validation still require further work before general use.
