(letrec ((even? (lambda (n)
                  (if (zero? n) #t (odd? (- n 1)))))
         (odd?  (lambda (n)
                  (if (zero? n) #f (even? (- n 1))))))
  (even? 88))
(display "here")
(newline)
(define a
  (lambda (k x1 x2 x3 x4 x5)
    (letrec ((b (lambda ()
                    (set! k (- k 1))
                    (a k b x1 x2 x3 x4))))
      (if (<= k 0)
          (+ (x4) (x5))
          (b)))))

(a 10 (lambda () 1) (lambda () -1) (lambda () -1) (lambda () 1) (lambda () 0))

(define test 3)
test
(set! test (lambda () 371))
(test)