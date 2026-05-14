(define caar (lambda (lst) 
        (car (car lst))))

(define cadr (lambda (lst) 
        (car (cdr lst))))

;;; syntax transformation of Dybvig's implementation
(define append
  (lambda args
    (letrec ((f (lambda (ls args)
                  (if (null? args)
                    ls
                    (letrec ((g (lambda (ls)
                                  (if (null? ls)
                                      (f (car args) (cdr args))
                                      (cons (car ls) (g (cdr ls)))))))
                      (g ls))))))
      (f '() args))))
      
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

