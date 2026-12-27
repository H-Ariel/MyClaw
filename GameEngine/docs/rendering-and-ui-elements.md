# Rendering, coordinates, and UI elements

`WindowManager` is the library's static facade over one window, Direct2D render target, DirectWrite factory, and the caches associated with that render target. UI elements draw through this facade; they do not create an independent graphics context.

## Window and coordinate model

The default logical camera size is 640 by 480. `WindowManager` tracks the real render-target size separately from `_camSize`; `setWindowScale` clamps scale to the inclusive range 1 through 3.5, sets the Direct2D render transform, and computes camera dimensions as real size divided by scale. `setDefaultWindowScale` chooses the smaller real-size-to-default-size ratio and then passes it through the same clamp.

`setWindowOffset` stores a camera/window offset. The rectangle and bitmap drawing paths subtract that offset before visibility checks and drawing. `isInCameraBounds` uses the same offset-adjusted rectangle check. The visibility test means a rectangle overlaps the camera area; it does not require the whole rectangle to fit inside it.

`WM_SIZE` calls `resizeRenderTarget`, updating the real size and camera size before notifying the current engine through `OnResize`. If adding coordinates or transforms, trace the specific drawing path: image/rectangle drawing, text layout, child HWND buttons, and mouse events do not all pass through an identical transform helper.

## Draw lifecycle and primitives

`BaseApp` brackets each engine draw with `BeginDraw`/`EndDraw`. It calls `Clear` only when `BaseEngine::clearScreen` is true. `WindowManager` provides rectangle outlines/fills, bitmap rendering, text, and a few game-oriented cover/hole effects. Brush instances are cached by color; bitmaps are cached by string key.

`drawBitmap` skips null or off-camera bitmaps, applies mirror/upside-down transforms when requested, draws with opacity, and restores the render target transform. UI element order is the order in `BaseEngine::_elementsList`; later entries draw over earlier entries unless the engine overrides `Draw`.

`Rectangle2D` extends `D2D1_RECT_F`. `intersects` uses strict comparisons, so rectangles that only touch at an edge do not intersect. `getCollision` returns four penetration distances in the `top`, `bottom`, `left`, and `right` fields when rectangles overlap, or an all-zero rectangle otherwise. `keepSmallest`/`keepLargest` zero the other components only when a unique strict minimum/maximum exists; ties leave the values unchanged.

## Image wrappers and cache

`WindowManager::createImage` takes a stable key, premultiplied RGBA pixel data, dimensions, and offsets. It creates a Direct2D bitmap only when the key is not already in the image map; a later call with the same key returns the existing cached image, even if the new pixel data differs. Choose keys that distinguish different image contents and any context that changes those contents.

`UIBaseImage` stores a raw bitmap pointer and draws via `WindowManager::drawImage`. Its destination rectangle is centered on `position`; the stored image offset adjusts the left/top edges, with mirroring affecting horizontal offset direction. `opacity`, `mirrored`, and `upsideDown` are per-wrapper draw properties. `getCopy()` copies the wrapper but shares the same bitmap pointer.

`UIColorfulImage` stores a map from color values to bitmap variants. `setCurrentColor(nullptr)` selects the transparent-key/default image; an unknown color also falls back to that default. `WindowManager::createColorfulImage` creates the regular bitmap plus one tinted bitmap per requested color. For each tint it replaces RGB on nontransparent source pixels while retaining source alpha.

Image lifetime is partly manual: `WindowManager` releases each cached wrapper's current `_bitmap` pointer during `Finalize`, while `clearImages` only erases matching map entries. Image wrappers and colorful variants hold raw COM pointers rather than releasing them in their destructors; the colorful variant map is not traversed by that cleanup. When changing cache-clearing or image ownership, trace all aliases and the finalization path; do not assume erasing the map also releases every bitmap.

The game's PID/PCX parsing and image-cache key resolution are covered in the central [asset loading guide](../../docs/assets-and-audio-pipeline.md).

## Text

`UITextElement` retains an `IDWriteTextFormat` created from its `FontData`, draws through `WindowManager`, and releases/replaces the format when `setFont` is called. It is suitable for text that is drawn repeatedly without changing font. `WindowManager::drawText`'s overload taking `FontData` instead creates a format for that call and releases it after drawing.

`UITextElement` positions its text layout rectangle around its center using its `size`; `color`, `text`, and font settings are independent element properties. `FontData` defaults to size 30 with Consolas, centered horizontally and vertically. When editing horizontal alignment, inspect the current `createTextFormat` switch: the `Right` enum maps to DirectWrite `LEADING`, and `Left` maps to `TRAILING`.

## Native buttons

`UIBaseButton` is not drawn by Direct2D: it creates a real child Win32 button window. Its `position` is the center of the child rectangle, and `size` determines the child HWND bounds. Its `Logic` updates the HWND position/size; its `GetRect` uses the same centered geometry.

The child window procedure calls `onClick(MouseButtons)` on button-up messages. It also forwards mouse movement to the parent engine's `mousePosition`, translating from child-local to the button's parent-relative coordinates because the parent does not receive child mouse-move messages. The callback is a direct callback, not a call to the engine's `OnMouseButtonUp`.

Create these elements only after `WindowManager` has initialized the parent HWND, and ensure the button is destroyed before that window. Keep the parent engine alive while the button's WndProc can dereference its raw `_parent` pointer.

## Related code

- `WindowManager.h/.cpp`: window, factories, transforms, Direct2D resources, and caches.
- `UIBaseElement.h/.cpp`: minimal polymorphic UI interface.
- `UIBaseImage.*`, `UIColorfulImage.*`: image geometry, tint variants, and wrapper copying.
- `UITextElement.*`: retained text format and layout.
- `UIBaseButton.*`: child HWND and mouse callback behavior.
- `Rectangle2D.*`: overlap and collision-depth helpers.
