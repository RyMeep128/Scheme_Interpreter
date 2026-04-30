(define square
  (lambda (x)
    (* x x)))

(define add-two
  (lambda (x)
    (+ x 2)))

(define sum-of-squares
  (lambda (a b)
    (+ (square a)
       (square b))))

(define factorial
  (lambda (n)
    (if (= n 0)
        1
        (* n (factorial (- n 1))))))

(define main
  (lambda ()
    (display (square 5))
    (newline)
    (display (add-two 10))
    (newline)
    (display (sum-of-squares 3 4))
    (newline)
    (display (factorial 10))
    (newline)))

(main)