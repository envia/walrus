;; Stack initialization at a catch handler must write the merged variable,
;; not the catch-only alias. Exercise both the normal and catch paths.
;;
;; This binary module passes an i32 through a typed try_table. A catch replaces
;; it with the tag's i32 payload and branches to the same result block.
;; The binary form preserves the handler layout that requires stack
;; initialization.
(module binary
  "\00asm" "\01\00\00\00"  ;; magic and version 1
  "\01\8a\80\80\80\00\02"  ;; type section, 2 types
  "\60\01\7f\00"           ;; type 0 (func (param i32))
  "\60\01\7f\01\7f"        ;; type 1 (func (param i32) (result i32))
  "\03\82\80\80\80\00\01"  ;; function section, 1 function
  "\01"                    ;; func 0 uses type 1
  "\0d\83\80\80\80\00\01"  ;; tag section, 1 tag
  "\00\00"                 ;; tag 0 uses type 0
  "\07\88\80\80\80\00\01"  ;; export section, 1 export
  "\04\74\65\73\74\00\00"  ;; export "test" (func 0)

  "\0a\9d\80\80\80\00\01"  ;; code section, 1 function body
  "\97\80\80\80\00\00"     ;; 23-byte body, no locals
  "\02\7f"                 ;; block $result (result i32)
  "\41\00"                 ;;   i32.const 0
  "\1f\01\01\00\00\00"     ;;   try_table (type 1) (catch 0 $result)
  "\20\00"                 ;;     local.get 0
  "\04\40"                 ;;     if
  "\41\2a"                 ;;       i32.const 42
  "\08\00"                 ;;       throw 0
  "\0b"                    ;;     end
  "\0b"                    ;;   end
  "\0b"                    ;; end
  "\0b"                    ;; end function
)

(assert_return (invoke "test" (i32.const 0)) (i32.const 0))
(assert_return (invoke "test" (i32.const 1)) (i32.const 42))
