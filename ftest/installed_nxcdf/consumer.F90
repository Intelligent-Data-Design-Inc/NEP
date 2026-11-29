! Author: Edward Hartnett, Intelligent Data Design, Inc.
program consumer
  use iso_c_binding
  use netcdf
  use nep_nxcdf
  implicit none
  integer :: n,d,v,i,mode
  integer(c_int16_t) :: bits(2),out(2)
  real(c_float) :: values(2)
  bits=[int(z'3c00',c_int16_t),int(z'bc00',c_int16_t)]
  call check(nf90_nxcdf_initialize())
  do i=1,2
    mode=nf90_nxcdf
    if(i==2) mode=ior(mode,nf90_netcdf4_model)
    call check(nf90_create('consumer.nc',mode,n))
    call check(nf90_def_dim(n,'x',2,d))
    if(i==1) then
      call check(nf90_def_var(n,'values',nf90_float16,[d],v))
    else
      call check(nf90_def_var(n,'values',nf90_float,[d],v))
    endif
    call check(nf90_enddef(n))
    call check(nf90_put_var_float16(n,v,bits))
    call check(nf90_close(n))
    call check(nf90_open('consumer.nc',nf90_nxcdf,n))
    call check(nf90_get_var_float16(n,v,out))
    if(any(bits/=out)) stop 2
    call check(nf90_get_var(n,v,values))
    if(any(values/=[1.0_c_float,-1.0_c_float])) stop 3
    call check(nf90_close(n))
  enddo
contains
  subroutine check(s)
    integer,intent(in) :: s
    if(s/=nf90_noerr) then
      print *, trim(nf90_strerror(s))
      stop 1
    endif
  end subroutine
end program
