(define caar (lambda (lst) 
        (car (car lst))))

(define cadr (lambda (lst) 
        (car (cdr lst))))

;(define append
;  (lambda (lst1 lst2)
;    (if (null? lst1)
;        lst2
;        (cons (car lst1)
;              (append (cdr lst1) lst2)))))

(define append
  (lambda lst
    (if (null? (car lst))
        (cdr lst)
        (cons (car (car lst))
              (append (cdr (car lst)) (cdr lst))))))



(define reverse
  (lambda (lst)
    (if (null? lst)
        '()
        (append
         (reverse (cdr lst))
         (list (car lst))))))

(define not
(lambda (bool) (if bool #f #t)))


;;;Taken from Dybvig
(define list?
  (lambda (x)
    (letrec ((race
              (lambda (h t)
                (if (pair? h)
                    (let ((h (cdr h)))
                      (if (pair? h)
                          (and (not (eq? h t))
                               (race (cdr h) (cdr t)))
                          (null? h)))
                    (null? h)))))
      (race x x))))

