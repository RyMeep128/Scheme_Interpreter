<<<<<<< HEAD
(define append
  (lambda (L1 L2)
  (if (null? L1)
      L2
      (cons (car L1)
            (append (cdr L1) L2)))))
(define zero?
  (lambda (n) (= 0 n)))

(define range
  (lambda (n)
    (if (zero? n)
        (quote ())
        (append (range (- n 1)) (list n)))))

(range 100)
=======
(zero? (- 1 1))
(= 0 0)
>>>>>>> 681ff68fdb24dc2e1006a9c14b1e47a0939f46fb
