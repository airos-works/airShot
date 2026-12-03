# air/OS Mobile Kit

The header is Mobile Kit version 4 from the air/OS Haiku fork, distributed
under the MIT license. Pinning the header lets airShot also build with Haiku
SDKs that predate Mobile Kit (or have an older version of it).

[Upstream header on the `mobile-direct-touch` branch](https://github.com/airos-works/haiku/blob/mobile-direct-touch/headers/os/MobileKit.h)
(origin/master 0f7172b2e8 plus direct touch). Version 4 adds
`SetDirectTouch()`, which the canvas uses. It also has the fixes that
reached master after version 3: `TableView::Invoke()` sends a row's message
once (610010f56c), the window skin is kept in a Haiku TLS slot instead of a
`thread_local` (fd6760ec84), and `PrepareWindow` leaves a filter that lets a
shell started later adopt a prepared dialog.
