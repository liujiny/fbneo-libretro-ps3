/* EPIC12 rows are installed in complete 32-row slabs, with a 16384-byte
 * stride, or share one zero row. Alignment/presence is constant within a slab.
 * Re-evaluate on every admission: lazy allocation may change the next batch.
 * This helper does not cache pointers or weaken the SPU-side DMA checks. */
#ifndef EPIC12_SPU_SLAB_ADMISSION_H
#define EPIC12_SPU_SLAB_ADMISSION_H
template<class Rows>
static bool e12_spu_slab_rows_admit(Rows &rows,unsigned sy,unsigned dy,unsigned n)
{
 for(unsigned i=0;i<n;){
  unsigned y=(sy+i)&4095u;
  if(!rows.source_aligned(y))return false;
  i+=32u-(y&31u);
 }
 for(unsigned y=dy;y<dy+n;){
  if(!rows.destination_valid(y))return false;
  y+=32u-(y&31u);
 }
 return true;
}
template<class Rows>
static bool e12_spu_slab_union_admit(Rows &rows,unsigned y0,unsigned y1)
{
 for(unsigned y=y0;y<=y1;){
  if(!rows.present(y))return false;
  y+=32u-(y&31u);
 }
 return true;
}
#endif
