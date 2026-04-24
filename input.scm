(let ((x 1)(y 2)(z 3))
  (let ((y 4)(u 5)(v 6))
    (let ((z 7)(v 8)(w 9))
      y)))

(let ((x 9) (y #t)) (if y x #f))
(if #f #t)
(let ((x 4) (x 2)) x)
(lambda (param) body)