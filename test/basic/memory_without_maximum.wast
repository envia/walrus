;; A memory without a maximum matches only imports without one.
(module $M
    (memory (export "memory") 1)
    (func (export "grow") (param i32) (result i32) (memory.grow (local.get 0)))
)
(register "M" $M)

(module (memory (import "M" "memory") 1))
(assert_unlinkable
    (module (memory (import "M" "memory") 1 65536))
    "incompatible import type"
)

;; The addresses of a 32-bit memory end at 65536 pages.
(assert_return (invoke $M "grow" (i32.const 65536)) (i32.const -1))
(assert_return (invoke $M "grow" (i32.const -1)) (i32.const -1))
(assert_return (invoke $M "grow" (i32.const 1)) (i32.const 1))
