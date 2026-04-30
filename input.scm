; error-tests.scm
; Run one expression at a time.

(display "=== arity errors ===")
(newline)




(car '(1) '(2))

(cdr)
(cdr '(1) '(2))

(caar)
(cadr)
(cddr)

(cons 1)
(cons 1 2 3)

(newline 1)