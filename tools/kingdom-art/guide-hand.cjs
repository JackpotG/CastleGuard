// 指尖在原点。白皮手套、铜边护腕与王城按钮的用色一致。
"use strict";
module.exports = ({plate,path,oval,line,down,gem}) => {
  plate('light','guide-hand',-28,-8,89,109,2,()=>{
    const glove='M-6 41L-6 6C-6 -4 7 -5 8 5L9 28Q15 19 23 27Q32 22 38 31Q48 29 50 39L49 53Q49 64 41 73L9 78L-19 55C-29 45 -19 36 -11 41L-6 46Z';
    path(glove,null,'#18202a80',9);
    path(glove,down(0,78,'#fffcee','#fff5d9','#cfa06c'),'#4a2c26',3);
    path('M-3 32L-3 7Q-3 1 3 2L4 32Z','#ffffff');
    path('M-18 46Q-15 42 -10 46L-3 54Q6 56 8 64L-6 59Z','#fff9e7');
    path('M0 62Q15 69 43 56L40 71L9 77Z','#ad754c61');
    for(const [x,y] of [[9,28],[23,27],[38,31]]){
      line(x,y,x+1,y+13,'#75462f',2.3);
      line(x+4,y+1,x+5,y+9,'#ffffff',2.7);
    }
    path('M4 73L45 65L51 84L10 93Z','#e7aa48','#4c2c22',3);
    path('M9 76L43 69L47 81L13 88Z','#1b5062','#fff1ab',1.4);
    gem(28,79,6,8,1);
  });
};
