(let ((x 1)(y 2)(z 3))
  (let ((y 4)(u 5)(v 6))
    (let ((z 7)(v 8)(w 9))
      y)))

(let ((x 9) (y #t)) (if y x #f))
(if #f #t)
;((lambda (x y z) x) 3)

((((lambda (x y z )
(lambda ( y u v) 
(lambda ( z v w)
     z)))1 2 3)4 5 6)7 8 9)