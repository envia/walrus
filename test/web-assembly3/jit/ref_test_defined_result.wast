;; A defined ref.test has an i32 result even though its input is a reference.
;; Exercise the result through a handler stack initialization and on both the
;; normal and catch paths. The binary form preserves the handler layout that
;; requires the stack initialization.
(module binary
  "\00asm" "\01\00\00\00"  ;; magic and version 1
  "\01\8c\80\80\80\00\03"  ;; type section, 3 types
  "\5f\00"                 ;; type 0 (struct)
  "\60\01\7f\00"           ;; type 1 (func (param i32))
  "\60\01\7f\01\7f"        ;; type 2 (func (param i32) (result i32))
  "\03\82\80\80\80\00\01"  ;; function section, 1 function
  "\02"                    ;; func 0 uses type 2
  "\0d\83\80\80\80\00\01"  ;; tag section, 1 tag
  "\00\01"                 ;; tag 0 uses type 1
  "\07\88\80\80\80\00\01"  ;; export section, 1 export
  "\04\74\65\73\74\00\00"  ;; export "test" (func 0)

  "\0a\a0\80\80\80\00\01"  ;; code section, 1 function body
  "\9a\80\80\80\00\00"     ;; 26-byte body, no locals
  "\02\7f"                 ;; block $result (result i32)
  "\d0\6e"                 ;;   ref.null any
  "\fb\14\00"              ;;   ref.test (ref 0)
  "\1f\02\01\00\00\00"     ;;   try_table (type 2) (catch 0 $result)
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
