template<class A> bool same7(const A &old,const sim::Snapshot &next){
 auto packed=next;sim::packSmall(packed);
 return !memcmp(&old,&packed.world,sizeof old);
}
