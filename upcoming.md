# v4 status

## Zero-copy render path
- [x] Setting `homeless_zero_copy`
- [x] Auto PBO + MT + manual vflip when ZC on
- [x] Auto NVENC if ZC + CPU selected
- [x] CUDA hwdevice for NVENC, D3D11VA for AMF/QSV (ZC)
- [x] `av_hwframe_ctx` pool (CUDA / D3D11 + NV12 sw_format)
- [x] `av_hwframe_transfer_data` upload → encode on GPU
- [x] Preserve HW pix_fmt; SW convert RGB→NV12 before transfer

## Note
True GL texture → CUDA interop (no glReadPixels at all) still needs
`cudaGraphicsGLRegisterImage` + matching FFmpeg/CUDA runtime on the build machine.
Current path is the standard FFmpeg “HW frames” zero-copy encode path after one device upload.
