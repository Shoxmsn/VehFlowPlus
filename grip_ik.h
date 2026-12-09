/* Visual two-bone IK. All data is in world space, as in CPed::GetBonePosition.
 * No physical positions, inputs or bike state are written by this code. */
static Vec vadd(Vec a,Vec b){return Vec{a.x+b.x,a.y+b.y,a.z+b.z};}
static Vec vsub(Vec a,Vec b){return Vec{a.x-b.x,a.y-b.y,a.z-b.z};}
static Vec vmul(Vec a,float s){return Vec{a.x*s,a.y*s,a.z*s};}
static float vdot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static Vec vcross(Vec a,Vec b){return Vec{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float vlen(Vec a){return root(vdot(a,a));}
static Vec vunit(Vec a){float l=vlen(a);return l>0.00001f?vmul(a,1/l):Vec{0,0,0};}
static bool finite3(Vec a){return absf(a.x)<20000 && absf(a.y)<20000 && absf(a.z)<20000;}
static Vec reject(Vec a,Vec n){return vsub(a,vmul(n,vdot(a,n)));}
/* Solve a shoulder-elbow-wrist chain while retaining measured limb lengths. */
static bool solveArm(Vec s,Vec e,Vec w,Vec target,Vec pole,Vec *ne,Vec *nw){
    float l1=vlen(vsub(e,s)),l2=vlen(vsub(w,e)),d=vlen(vsub(target,s));
    if(!(l1>0.10f && l1<0.60f && l2>0.10f && l2<0.60f && d>0.015f && d<2.0f))return false;
    Vec n=vunit(vsub(target,s));
    d=clamp(d,absf(l1-l2)+0.015f,l1+l2-0.012f);
    float along=(l1*l1-l2*l2+d*d)/(2*d);
    float bend=root(clamp(l1*l1-along*along,0,l1*l1));
    Vec oldPole=reject(vsub(e,s),n),desiredPole=reject(pole,n);
    /* Downward/outward elbows, with a little of the original pose to retain character. */
    Vec b=vunit(vadd(vmul(vunit(desiredPole),0.85f),vmul(vunit(oldPole),0.15f)));
    if(vlen(b)<0.1f)b=vunit(vcross(n,Vec{0,1,0}));
    if(vlen(b)<0.1f)b=vunit(vcross(n,Vec{1,0,0}));
    *ne=vadd(s,vadd(vmul(n,along),vmul(b,bend)));*nw=vadd(s,vmul(n,d));
    return finite3(*ne)&&finite3(*nw);
}
struct Rot {Vec axis;float c,s;};
static Rot rotationBetween(Vec a,Vec b){
    a=vunit(a);b=vunit(b);Vec cr=vcross(a,b);float sn=vlen(cr),cs=clamp(vdot(a,b),-1,1);
    if(sn<0.0001f){if(cs>=0)return Rot{{0,0,1},1,0};
        cr=vcross(a,Vec{0,0,1});if(vlen(cr)<0.1f)cr=vcross(a,Vec{0,1,0});return Rot{vunit(cr),-1,0};}
    return Rot{vmul(cr,1/sn),cs,sn};
}
static Vec applyRot(Rot r,Vec a){return vadd(vadd(vmul(a,r.c),vmul(vcross(r.axis,a),r.s)),vmul(r.axis,vdot(r.axis,a)*(1-r.c)));}
static Vec col3(const float* m,int off){return Vec{m[off],m[off+1],m[off+2]};}
static void set3(float* m,int off,Vec a){m[off]=a.x;m[off+1]=a.y;m[off+2]=a.z;}
static Vec transform(const float* m,Vec a){return vadd(col3(m,12),vadd(vadd(vmul(col3(m,0),a.x),vmul(col3(m,4),a.y)),vmul(col3(m,8),a.z)));}
static void transformBone(float* m,Rot r,Vec oldPivot,Vec newPivot){
    for(int i=0;i<12;i+=4)set3(m,i,applyRot(r,col3(m,i)));
    set3(m,12,vadd(newPivot,applyRot(r,vsub(col3(m,12),oldPivot))));
}
