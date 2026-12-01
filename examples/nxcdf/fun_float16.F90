! Fun with 16-bit floats, in Fortran.
!
! The nep_nxcdf module gives Fortran programs the nxCDF backend and
! the two half-precision types, nf90_float16 and nf90_bfloat16. The
! I/O generics nf90_put_var_float16 / nf90_get_var_float16 (and the
! bfloat16 pair) move raw 16-bit patterns in integer(c_int16_t)
! buffers: the library stores and returns the bits exactly, and your
! program decides what the bits mean.
!
! Author: Edward Hartnett, Intelligent Data Design, Inc.
program fun_float16
  use iso_c_binding
  use netcdf
  use nep_nxcdf
  implicit none
  integer :: ncid, dims(2), var_f16, var_bf16, stat
  integer(c_int16_t) :: bits(2,3), bits_in(2,3)
  ! Some IEEE-754 float16 bit patterns: 0.0, -0.0, 1.0, -1.0, inf,
  ! and a NaN.
  bits = reshape([int(z'0000',c_int16_t), int(z'8000',c_int16_t), &
       int(z'3c00',c_int16_t), int(z'bc00',c_int16_t), &
       int(z'7c00',c_int16_t), int(z'7e01',c_int16_t)], [2,3])

  print *, 'Having fun with float16 in Fortran...'

  ! Load the nxCDF backend and create a file with one float16 and one
  ! bfloat16 variable over the same dimensions.
  call check(nf90_nxcdf_initialize())
  call check(nf90_create('fun_float16_f90.nc', nf90_nxcdf, ncid))
  call check(nf90_def_dim(ncid, 'x', 2, dims(1)))
  call check(nf90_def_dim(ncid, 'y', 3, dims(2)))
  call check(nf90_def_var(ncid, 'half', nf90_float16, dims, var_f16))
  call check(nf90_def_var(ncid, 'bhalf', nf90_bfloat16, dims, var_bf16))
  call check(nf90_enddef(ncid))

  ! Write the same bit patterns to both variables, then read them
  ! back. The bits are stored verbatim: 1.0 is z'3c00' in float16 but
  ! z'3f80' in bfloat16, so what the values mean is up to the reader.
  call check(nf90_put_var_float16(ncid, var_f16, bits))
  call check(nf90_put_var_bfloat16(ncid, var_bf16, bits))
  call check(nf90_close(ncid))

  call check(nf90_open('fun_float16_f90.nc', nf90_nxcdf, ncid))
  call check(nf90_inq_varid(ncid, 'half', var_f16))
  call check(nf90_inq_varid(ncid, 'bhalf', var_bf16))
  bits_in = -1
  call check(nf90_get_var_float16(ncid, var_f16, bits_in))
  if (any(bits_in /= bits)) stop 2
  call check(nf90_get_var_bfloat16(ncid, var_bf16, bits_in))
  if (any(bits_in /= bits)) stop 3
  call check(nf90_close(ncid))

  print *, 'SUCCESS!'
contains
  subroutine check(status)
    integer, intent(in) :: status
    if (status /= nf90_noerr) then
       print *, trim(nf90_strerror(status))
       stop 2
    end if
  end subroutine check
end program fun_float16
