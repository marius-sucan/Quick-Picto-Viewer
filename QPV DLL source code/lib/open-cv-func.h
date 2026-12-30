DLL_API int DLL_CALLCONV openCVdiffBlendBitmap(unsigned char* bgrImageData, int w, int h, int Stride, int bpp, int offsetX, int offsetY, int preblur, int postblur, int invert, float prebrighten, float precontrast, float postbrighten, float postcontrast) {
// works best with 24 bits images 
    int clr = (bpp==32) ? CV_8UC4 : CV_8UC3;
    cv::Mat bitmap(h, w, clr, bgrImageData, Stride);
    if (precontrast!=1 || prebrighten!=0)
       bitmap.convertTo(bitmap, -1, precontrast, prebrighten);

    cv::Mat otherData = bitmap.clone();
    if (preblur % 2 != 1)
       preblur++;
    if (postblur % 2 != 1)
       postblur++;
    if (preblur>0)
       cv::stackBlur(otherData, otherData, cv::Size(preblur, preblur));

    // Define the region of interest (ROI) for shifting; an offset as large as the selection
    // [3 px or less] leaves nothing to shift, and a negative ROI would throw
    const int roiW = bitmap.cols - abs(offsetX);
    const int roiH = bitmap.rows - abs(offsetY);
    if (roiW>0 && roiH>0)
    {
       cv::Rect sourceROI(max(0, offsetX), max(0, offsetY), roiW, roiH);
       cv::Rect destROI(max(0, -offsetX), max(0, -offsetY), roiW, roiH);
       otherData(sourceROI).copyTo(bitmap(destROI));
    }
    cv::subtract(bitmap, otherData, bitmap);
    if (postcontrast!=1 || postbrighten!=0)
       bitmap.convertTo(bitmap, -1, postcontrast, postbrighten);

    #pragma omp parallel for schedule(dynamic) default(none) // num_threads(3)
    for (int y = 0; y < bitmap.rows; y++) {
        // walk the row channel-aware: the Mat is CV_8UC4 for 32-bit images,
        // where at<Vec3b>() would step 3 bytes over 4-byte pixels
        const int nch = bitmap.channels();
        unsigned char* row = bitmap.ptr<unsigned char>(y);
        for (int x = 0; x < bitmap.cols; x++) {
            unsigned char* pixel = row + (INT64)x * nch;
            int gray = clamp( ( pixel[0] + pixel[1] + pixel[2] ) / 3, 0, 255 );
            if (invert==1)
               gray = 255 - gray;
            pixel[0] = gray;
            pixel[1] = gray;
            pixel[2] = gray;
        }
    }

    if (bpp==32)
    {
       bitmap.forEach<cv::Vec4b> ( [&](cv::Vec4b& pixel, const int* position) -> void {
             pixel[3] = 255;
       });
    }

    if (postblur>0)
       cv::stackBlur(bitmap, bitmap, cv::Size(postblur, postblur));

    return 1;
}

DLL_API int DLL_CALLCONV openCVedgeDetection(unsigned char *imageData, int w, int h, int xa, int ya, int ks, int preblur, int postblur, int invert, float prebrighten, float precontrast, float postbrighten, float postcontrast, int modus, int Stride, int bpp) {
    int clr = (bpp==32) ? CV_8UC4 : CV_8UC3;
    cv::Mat image(h, w, clr, imageData, Stride);
    QPV_DBG("openCVedgeDetection step 1; modus = " + std::to_string( modus ) + " | xa = " + std::to_string( xa ) + " | ya = " + std::to_string( ya ) + " | ks= " + std::to_string( ks ) );
    QPV_DBG("openCVedgeDetection step 1; prebrighten = " + std::to_string( prebrighten ) + " | precontrast = " + std::to_string( precontrast ) );

    cv::Mat grayImage;
    if (precontrast!=1 || prebrighten!=0)
    {
       image.convertTo(image, -1, precontrast, prebrighten);
       if (bpp==32)
       {
          image.forEach<cv::Vec4b> ( [&](cv::Vec4b& pixel, const int* position) -> void {
                pixel[3] = 255;
          });
       }
    }

    if (preblur % 2 != 1)
       preblur++;
    if (postblur % 2 != 1)
       postblur++;

    cv::cvtColor(image, grayImage, cv::COLOR_BGR2GRAY);
    if (preblur>0)
       cv::stackBlur(grayImage, grayImage, cv::Size(preblur, preblur));

    cv::Mat gradXY, absGradXY, edgeImage;
    cv::Mat gradX, absGradX, gradY, absGradY;
    if (modus<=2)
    {
       if (ks==1)
       {
          if (xa > 2)
             xa = 2;
          if (ya > 2)
             ya = 2;
       } else if (ks>2)
       {
          if (xa >= ks)
             xa = ks - 1;
          if (ya >= ks)
             ya = ks - 1;
       }

       // fnOutputDebug("openCVedgeDetection step Sobel | xa = " + std::to_string( xa ) + " | ya = " + std::to_string( ya ) + " | ks= " + std::to_string( ks ) );
       // optimal values xa=1, ya=0, xb=0, yb=1, ks=3
       if (xa==0 && ya==0)
       {
          edgeImage = cv::Mat::zeros(grayImage.size(), CV_8UC1); // Creates a black image
       } else if (modus==2 && xa>0 && ya>0)
       {
          cv::Sobel(grayImage, gradX, CV_16S, xa, 0, ks);
          cv::Sobel(grayImage, gradY, CV_16S, 0, ya, ks);
          cv::convertScaleAbs(gradX, absGradX);
          cv::convertScaleAbs(gradY, absGradY);
          cv::addWeighted(absGradX, 0.5, absGradY, 0.5, 0, edgeImage);
       } else
       {
          cv::Sobel(grayImage, gradXY, CV_16S, xa, ya, ks);
          cv::convertScaleAbs(gradXY, edgeImage);
       }
    } else if (modus==3)
    {
       if (xa==1 && ya==1)
       {
          cv::Sobel(grayImage, gradX, CV_16S, 1, 0, cv::FILTER_SCHARR);
          cv::Sobel(grayImage, gradY, CV_16S, 0, 1, cv::FILTER_SCHARR);
          cv::convertScaleAbs(gradX, absGradX);
          cv::convertScaleAbs(gradY, absGradY);
          cv::addWeighted(absGradX, 0.5, absGradY, 0.5, 0, edgeImage);
       } else if (xa==1 && ya==0 || xa==0 && ya==1)
       {
          cv::Sobel(grayImage, gradXY, CV_16S, xa, ya, cv::FILTER_SCHARR);
          cv::convertScaleAbs(gradXY, edgeImage);
       } else 
       {
          edgeImage = cv::Mat::zeros(grayImage.size(), CV_8UC1); // Creates a black image
       }
    } else if (modus==4)
    {
       if (ks % 2 != 1)
          ks++;
       if (ks>7)
          ks = 7;
       cv::Canny(grayImage, edgeImage, xa, ya, ks);
    }

    if (postblur>0)
       cv::stackBlur(edgeImage, edgeImage, cv::Size(postblur, postblur));
    if (invert==1)
       edgeImage = 255 - edgeImage;

    if (postcontrast!=1 || postbrighten!=0)
       edgeImage.convertTo(edgeImage, -1, postcontrast, postbrighten);

    // Convert edge image to RGB
    clr = (bpp==32) ? cv::COLOR_GRAY2BGRA : cv::COLOR_GRAY2BGR;
    cv::cvtColor(edgeImage, image, clr);
    QPV_DBG("openCVedgeDetection() done");
    return 1;
}

static int gdipRowsAlphaNot(const unsigned char *data, INT64 stride, int w, int h, int alpha);
static void gdipPremultiplyRows(const unsigned char *src, INT64 srcStride, unsigned char *dst, INT64 dstStride, int w, int h);
static int dissolveBitmapSeeded(int *imageData, int *newData, int Width, int Height, int rx, int ry, unsigned int nTime, unsigned int originX, unsigned int originY);

// the kernel sizes the blur filters take: odd ones; the median's is the mean of the two
static void openCVblurKernel(int &intensityX, int &intensityY, int &avg) {
    bool equal = (intensityX == intensityY) ? 1 : 0;
    if (intensityX % 2 != 1)
       intensityX++;
    if (intensityY % 2 != 1)
       intensityY++;

    avg = (intensityX + intensityY)/2;
    if (avg % 2 != 1)
       avg++;

    if (equal==1)
       intensityX = intensityY = min(intensityX, intensityY);
}

// the median from kernel 7 by the constant-time method (Perreault and Hebert) of OpenCV's medianBlur_8u_O1(), which runs on
// one thread and whose 16-bit counts overflow past kernel 255 (its assertion b < 16 fails): 32-bit counts for the window,
// column stripes of each channel on every thread, one bordered copy of the image; the edges replicate, as in cv::medianBlur()
static void medianBlurThreaded(cv::Mat &image, const int ksize) {
    const int r = ksize/2;
    const int cn = image.channels();
    const int W = image.cols;
    const int H = image.rows;
    cv::Mat src;
    cv::copyMakeBorder(image, src, 0, 0, r, r, cv::BORDER_REPLICATE);
    const int threads = omp_get_max_threads();
    const int S = max(64, (W*cn + 2*threads - 1)/(2*threads));
    const int stripes = (W + S - 1)/S;
    const UINT t = (UINT)(2*r*r + 2*r);
    QPV_DBG("medianBlurThreaded: " + std::to_string(W) + " x " + std::to_string(H) + " | channels = " + std::to_string(cn) + " | kernel = " + std::to_string(ksize) + " | stripes = " + std::to_string(stripes) + " of " + std::to_string(S) + " px | threads = " + std::to_string(threads));
    std::atomic<int> failed(0);
    // channel by channel, so that the stripes at work at once write to rows of their own
    #pragma omp parallel for schedule(dynamic, 1)
    for (int item = 0; item < stripes*cn; item++)
    {
        try
        {
            const int c = item/stripes;
            const int x0 = (item % stripes)*S;
            const int sw = min(S, W - x0);
            const int n = sw + 2*r;
            std::vector<unsigned short> hc((size_t)n*16, 0), hf((size_t)n*256, 0);
            for (int q = -r; q <= r; q++)
            {
                const unsigned char *p = src.ptr(min(H - 1, max(0, q))) + (size_t)x0*cn + c;
                for (int j = 0; j < n; j++)
                {
                    const int v = p[(size_t)j*cn];
                    hc[(size_t)j*16 + (v >> 4)]++;
                    hf[(size_t)j*256 + v]++;
                }
            }

            for (int y = 0; y < H; y++)
            {
                if (y>0)
                {
                   const unsigned char *po = src.ptr(max(0, y - r - 1)) + (size_t)x0*cn + c;
                   const unsigned char *pi = src.ptr(min(H - 1, y + r)) + (size_t)x0*cn + c;
                   for (int j = 0; j < n; j++)
                   {
                       const int vo = po[(size_t)j*cn];
                       const int vi = pi[(size_t)j*cn];
                       hc[(size_t)j*16 + (vo >> 4)]--;
                       hf[(size_t)j*256 + vo]--;
                       hc[(size_t)j*16 + (vi >> 4)]++;
                       hf[(size_t)j*256 + vi]++;
                   }
                }

                // the window of output x is the stripe's columns x .. x + 2r; kf[k] holds the fine counts of coarse bin k
                // for the window that ends before column luc[k], 0 when it holds none
                UINT kc[16] = {0};
                UINT kf[16][16];
                int luc[16] = {0};
                for (int j = 0; j <= 2*r; j++)
                    for (int k = 0; k < 16; k++)
                        kc[k] += hc[(size_t)j*16 + k];

                unsigned char *out = image.ptr(y) + (size_t)x0*cn + c;
                for (int x = 0; x < sw; x++)
                {
                    if (x>0)
                    {
                       const unsigned short *a = &hc[(size_t)(x + 2*r)*16];
                       const unsigned short *d = &hc[(size_t)(x - 1)*16];
                       for (int k = 0; k < 16; k++)
                           kc[k] += a[k] - d[k];
                    }

                    UINT sum = 0;
                    int k = 0;
                    for (; k < 15; k++)
                    {
                        if (sum + kc[k]>t)
                           break;
                        sum += kc[k];
                    }

                    UINT *f = kf[k];
                    if (luc[k]<=x)
                    {
                       for (int b = 0; b < 16; b++)
                           f[b] = 0;
                       for (int j = x; j <= x + 2*r; j++)
                       {
                           const unsigned short *a = &hf[(size_t)j*256 + k*16];
                           for (int b = 0; b < 16; b++)
                               f[b] += a[b];
                       }
                    } else
                    {
                       for (int j = luc[k]; j <= x + 2*r; j++)
                       {
                           const unsigned short *a = &hf[(size_t)j*256 + k*16];
                           const unsigned short *d = &hf[(size_t)(j - 2*r - 1)*256 + k*16];
                           for (int b = 0; b < 16; b++)
                               f[b] += a[b] - d[b];
                       }
                    }
                    luc[k] = x + 2*r + 1;

                    int b = 0;
                    for (; b < 15; b++)
                    {
                        if (sum + f[b]>t)
                           break;
                        sum += f[b];
                    }
                    out[(size_t)x*cn] = (unsigned char)(16*k + b);
                }
            }
        } catch (const std::exception &ex)
        {
            failed = 1;
            QPV_DBG("medianBlurThreaded: stripe " + std::to_string(item % stripes) + " of channel " + std::to_string(item/stripes) + " failed: " + ex.what());
        } catch (...)
        {
            failed = 1;
            QPV_DBG("medianBlurThreaded: stripe " + std::to_string(item % stripes) + " of channel " + std::to_string(item/stripes) + " failed: unknown exception");
        }
    }
    if (failed==1)
       throw std::bad_alloc();
}

static INT64 floorDivInt64(const INT64 a, const INT64 b) {
    return (a>=0) ? a/b : -((-a + b - 1)/b);
}

// the taps of a Gaussian of sigma over cells of s px, out to the kernel radius r: the cell means and the bilinear
// steps take (s*s - 1)/4 of the variance
static void gaussianReducedTaps(std::vector<float> &taps, const double sigma, const int s, const int r) {
    const int R = (r + s - 1)/s;
    const double sl = sqrt(max(sigma*sigma - (s*s - 1)/4.0, 0.25))/s;
    taps.resize((size_t)2*R + 1);
    double sum = 0;
    for (int t = -R; t <= R; t++)
    {
        taps[t + R] = (float)exp(-(double)t*t/(2*sl*sl));
        sum += taps[t + R];
    }
    for (auto &w : taps)
        w = (float)(w/sum);
}

// the Gaussian of [cx, cx + cw) x [cy, cy + ch) of the window at wx0, wy0, from a copy reduced by cells of sx x sy:
// cell means, a float Gaussian, then bilinear steps back; the cells sit on a grid anchored at the image origin, so
// every tile reads the same cells, and the image edges reflect as BORDER_REFLECT_101 does
static void gaussianBlurReduced(unsigned char *win, const INT64 stride, const int cn, const int wx0, const int wy0, const int imgW, const int imgH, const int cx, const int cy, const int cw, const int ch, const int sx, const int sy, const std::vector<float> &tapsX, const std::vector<float> &tapsY) {
    const int Rx = (int)tapsX.size()/2;
    const int Ry = (int)tapsY.size()/2;
    const int gx0 = wx0 + cx;
    const int gy0 = wy0 + cy;
    // the cells the bilinear steps read
    const int oAx = (int)floorDivInt64(2*(INT64)gx0 + 1 - sx, 2*(INT64)sx);
    const int oBx = (int)floorDivInt64(2*(INT64)(gx0 + cw - 1) + 1 - sx, 2*(INT64)sx) + 1;
    const int oAy = (int)floorDivInt64(2*(INT64)gy0 + 1 - sy, 2*(INT64)sy);
    const int oBy = (int)floorDivInt64(2*(INT64)(gy0 + ch - 1) + 1 - sy, 2*(INT64)sy) + 1;
    const int nOx = oBx - oAx + 1;
    const int nOy = oBy - oAy + 1;
    const int nIx = nOx + 2*Rx;
    const int nIy = nOy + 2*Ry;
    const int iAx = oAx - Rx;
    const int iAy = oAy - Ry;
    std::vector<int> colOff((size_t)nIx*sx);
    for (int i = 0; i < nIx*sx; i++)
        colOff[i] = (cv::borderInterpolate(iAx*sx + i, imgW, cv::BORDER_REFLECT_101) - wx0)*cn;

    const int threads = omp_get_max_threads();
    const size_t cellRow = (size_t)nIx*cn;
    const size_t outRow = (size_t)nOx*cn;
    std::vector<float> blurX((size_t)nIy*outRow);
    std::vector<UINT> sums((size_t)threads*cellRow);
    std::vector<float> means((size_t)threads*cellRow);
    const float inv = 1.0f/((float)sx*sy);
    #pragma omp parallel for schedule(static)
    for (int jc = 0; jc < nIy; jc++)
    {
        UINT *s = sums.data() + (size_t)omp_get_thread_num()*cellRow;
        float *m = means.data() + (size_t)omp_get_thread_num()*cellRow;
        memset(s, 0, cellRow*sizeof(UINT));
        for (int q = 0; q < sy; q++)
        {
            const unsigned char *row = win + (INT64)(cv::borderInterpolate((iAy + jc)*sy + q, imgH, cv::BORDER_REFLECT_101) - wy0)*stride;
            const int *o = colOff.data();
            for (int i = 0; i < nIx; i++)
            {
                UINT *d = s + (size_t)i*cn;
                for (int p = 0; p < sx; p++, o++)
                    for (int c = 0; c < cn; c++)
                        d[c] += row[*o + c];
            }
        }
        for (size_t i = 0; i < cellRow; i++)
            m[i] = s[i]*inv;

        float *out = blurX.data() + (size_t)jc*outRow;
        for (int o = 0; o < nOx; o++)
            for (int c = 0; c < cn; c++)
            {
                const float *src = m + (size_t)o*cn + c;
                float acc = 0;
                for (int t = 0; t <= 2*Rx; t++)
                    acc += tapsX[t]*src[(size_t)t*cn];
                out[(size_t)o*cn + c] = acc;
            }
    }

    std::vector<int> xi(cw);
    std::vector<float> xf(cw);
    for (int x = 0; x < cw; x++)
    {
        const INT64 num = 2*(INT64)(gx0 + x) + 1 - sx;
        const INT64 i0 = floorDivInt64(num, 2*(INT64)sx);
        xi[x] = (int)(i0 - oAx);
        xf[x] = (float)(num - i0*2*sx)/(2.0f*sx);
    }

    std::vector<float> rows((size_t)threads*3*outRow);
    #pragma omp parallel for schedule(dynamic)
    for (int oj = 0; oj < nOy - 1; oj++)
    {
        // the image rows between cell rows oAy + oj and oAy + oj + 1
        const INT64 J = oAy + oj;
        const int y0 = max(gy0, (int)-floorDivInt64(-(2*(INT64)sy*J + sy - 1), 2));
        const int y1 = min(gy0 + ch, (int)-floorDivInt64(-(2*(INT64)sy*(J + 1) + sy - 1), 2));
        if (y0>=y1)
           continue;

        float *b0 = rows.data() + (size_t)omp_get_thread_num()*3*outRow;
        float *b1 = b0 + outRow;
        float *lerp = b1 + outRow;
        for (int k = 0; k < 2; k++)
        {
            float *b = (k==0) ? b0 : b1;
            for (size_t i = 0; i < outRow; i++)
            {
                const float *src = blurX.data() + (size_t)(oj + k)*outRow + i;
                float acc = 0;
                for (int t = 0; t <= 2*Ry; t++)
                    acc += tapsY[t]*src[(size_t)t*outRow];
                b[i] = acc;
            }
        }

        for (int y = y0; y < y1; y++)
        {
            const float fy = (float)(2*(INT64)y + 1 - sy - 2*(INT64)sy*J)/(2.0f*sy);
            for (size_t i = 0; i < outRow; i++)
                lerp[i] = b0[i] + (b1[i] - b0[i])*fy;

            unsigned char *px = win + (INT64)(y - wy0)*stride + (INT64)cx*cn;
            for (int x = 0; x < cw; x++)
            {
                const float *a = lerp + (size_t)xi[x]*cn;
                for (int c = 0; c < cn; c++)
                {
                    const float v = a[c] + (a[c + cn] - a[c])*xf[x];
                    px[(size_t)x*cn + c] = (unsigned char)min(255, max(0, (int)(v + 0.5f)));
                }
            }
        }
    }
}

// large Gaussian kernels blur a copy reduced by cells of a fifth of the sigma; an axis whose kernel size stops short of
// 2.5 sigma keeps its pixels, as cells would round the corners of the cut; 0 and cells of 1 x 1 when no axis gets 3 px
static int gaussianReducedCells(const int kx, const int ky, double &sigma, int &cellX, int &cellY) {
    sigma = (kx + ky)/12.0f;
    cellX = (kx/2>=2.5*sigma) ? (int)(sigma/5) : 1;
    cellY = (ky/2>=2.5*sigma) ? (int)(sigma/5) : 1;
    if (max(cellX, cellY)>=3)
       return 1;

    cellX = cellY = 1;
    return 0;
}

static void openCVblurMat(cv::Mat &image, int intensityX, int intensityY, int avg, int modus, int circle) {
    int type = (circle==1) ? cv::MORPH_ELLIPSE : cv::MORPH_RECT;
    // cv::blur(image, image, cv::Size(951, 951));
    if (modus==0) {
       cv::blur(image, image, cv::Size(intensityX, intensityY));
    } else if (modus==1) {
       cv::stackBlur(image, image, cv::Size(intensityX, intensityY));
    } else if (modus==2) {
       double sigma;
       int cellX, cellY;
       if (gaussianReducedCells(intensityX, intensityY, sigma, cellX, cellY)==1)
       {
          std::vector<float> tapsX, tapsY;
          gaussianReducedTaps(tapsX, sigma, cellX, intensityX/2);
          gaussianReducedTaps(tapsY, sigma, cellY, intensityY/2);
          gaussianBlurReduced(image.data, (INT64)image.step[0], image.channels(), 0, 0, image.cols, image.rows, 0, 0, image.cols, image.rows, cellX, cellY, tapsX, tapsY);
       } else
          cv::GaussianBlur(image, image, cv::Size(intensityX, intensityY), sigma);
    } else if (modus==3) {
       if (avg>=7)
          medianBlurThreaded(image, avg);
       else
          cv::medianBlur(image, image, avg);
    } else if (modus==4) {
       cv::Mat shape = cv::getStructuringElement(type, cv::Size(intensityX, intensityY));
       cv::dilate(image, image, shape);
    } else if (modus==5) {
       cv::Mat shape = cv::getStructuringElement(type, cv::Size(intensityX, intensityY));
       cv::erode(image, image, shape);
    } else if (modus==6) {
       cv::Mat shape = cv::getStructuringElement(type, cv::Size(intensityX, intensityY));
       cv::morphologyEx(image, image, cv::MORPH_OPEN, shape);
    } else if (modus==7) {
       cv::Mat shape = cv::getStructuringElement(type, cv::Size(intensityX, intensityY));
       cv::morphologyEx(image, image, cv::MORPH_CLOSE, shape);
    }
}

DLL_API int DLL_CALLCONV openCVblurFilters(unsigned char *imageData, int w, int h, int intensityX, int intensityY, int modus, int circle, int Stride, int bpp, int asData) {
    int clr = (bpp==32) ? CV_8UC4 : CV_8UC3;
    cv::Mat image(h, w, clr, imageData, Stride);
    int avg = 0;
    openCVblurKernel(intensityX, intensityY, avg);
    QPV_DBG("openCVblurFilters step 1; modus = " + std::to_string( modus ) + " | inX = " + std::to_string( intensityX ) + " | inY = " + std::to_string( intensityY )  + " | w = " + std::to_string( w ) + " | h = " + std::to_string( h ) );
    // straight ARGB: where the alpha varies, the filters see premultiplied colours, so a transparent pixel's colour
    // stays hidden; asData=1 filters the channels as they are
    const int premultiplied = (bpp==32 && asData!=1) ? gdipRowsAlphaNot(imageData, Stride, w, h, imageData[3]) : 0;
    if (premultiplied==1)
       gdipPremultiplyRows(imageData, Stride, imageData, Stride, w, h);

    openCVblurMat(image, intensityX, intensityY, avg, modus, circle);
    if (premultiplied==1)
    {
       #pragma omp parallel for schedule(static)
       for (int y = 0; y < h; y++)
           WICunpremultiplyBGRA(imageData + (INT64)y * Stride, w, 1, Stride);
    }

    QPV_DBG("openCVblurFilters done");
    return 1;
}

// The blur filters on a huge image, in place, one tile a call: BlurHugeBitmapBegin(), BlurHugeBitmapTile()
// for each tile in turn, BlurHugeBitmapEnd(). A tile is filtered in a window that adds the halo the filter
// reaches, gathered as the pixels were before the blur: lineCarry keeps the originals of the previous line of
// tiles that the halo reaches, stepCarry those of the previous tile, and pending this tile's for the next line,
// until the next tile has read the line carry.
struct HugeBlurRect {
    const unsigned char *data;
    INT64 stride;
    int x, y, w, h;
};

static struct HugeBlurJob {
    unsigned char *bits = NULL;
    INT64 stride = 0;
    int w = 0, h = 0, bpp = 0, bpc = 0, winBpc = 0;
    int x1 = 0, y1 = 0, x2 = 0, y2 = 0;    // the box written: [x1, x2) x [y1, y2), in buffer rows
    int hx = 0, hy = 0, side = 0, tilesX = 0, tilesY = 0, next = 0;
    int byColumns = 0;                     // the lines of tiles run down the columns
    int modus = 0, kx = 0, ky = 0, avg = 0, circle = 0, premultiply = 0;
    int cellX = 1, cellY = 1;              // the cells of the Gaussian's reduced copy, 1 x 1 for none
    const char *stage = "";                // the step a tile has reached, for the debug log
    unsigned int seed = 0;
    int opacity = 0, blendMode = 0, flipLayers = 0, keepAlpha = 0, linearGamma = 0;
    int fx = 0, invertColors = 0, altSat = 0, saturation = 0, altBright = 0, brightness = 0, contrast = 0, hue = 0, noClamping = 0;
    int pendX = 0, pendY = 0, pendW = 0, pendH = 0;
    std::vector<unsigned char> window, window2, lineCarry, stepCarry, pending;
    std::vector<float> tapsX, tapsY;
} hugeBlur;

// bytes of window, window2, lineCarry, stepCarry and pending
static void hugeBlurBufferSizes(const HugeBlurJob &j, INT64 *s) {
    const INT64 boxW = j.x2 - j.x1;
    const INT64 boxH = j.y2 - j.y1;
    const INT64 winW = min(min((INT64)j.side, boxW) + 2 * j.hx, (INT64)j.w);
    const INT64 winH = min(min((INT64)j.side, boxH) + 2 * j.hy, (INT64)j.h);
    s[0] = winW * winH * j.winBpc;
    s[1] = (j.modus==8) ? winW * winH * 4 : 0;
    s[2] = ((j.byColumns==1) ? boxH * j.hx : boxW * j.hy) * j.bpc;
    s[3] = (INT64)j.side * ((j.byColumns==1) ? j.hy : j.hx) * j.bpc;
    s[4] = (INT64)j.side * ((j.byColumns==1) ? j.hx : j.hy) * j.bpc;
}

static void hugeBlurCopyRect(unsigned char *dst, const INT64 dstStride, const unsigned char *src, const INT64 srcStride, const INT64 rowBytes, const int rows) {
    if (rowBytes<1)
       return;

    for (int y = 0; y < rows; y++)
        memcpy(dst + (INT64)y * dstStride, src + (INT64)y * srcStride, (size_t)rowBytes);
}

// a 24-bit image fills the 32-bit window of the dissolve with opaque pixels
static void hugeBlurCopyPixels(unsigned char *dst, const unsigned char *src, const int n, const int srcBpc, const int dstBpc) {
    if (n<1)
       return;

    if (srcBpc==dstBpc)
    {
       memcpy(dst, src, (size_t)n * srcBpc);
       return;
    }

    for (int i = 0; i < n; i++, dst += 4, src += 3)
    {
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = 255;
    }
}

// a window row: from the carries where they hold the originals of a written tile, else from the image
static void hugeBlurGatherRow(const HugeBlurJob &j, const HugeBlurRect *carry, const int n, const int y, const int wx0, const int wx1, unsigned char *dst) {
    const unsigned char *row = j.bits + (INT64)y * j.stride;
    int x = wx0;
    for (int k = 0; k < n; k++)
    {
        const HugeBlurRect &c = carry[k];
        const int a = max(x, c.x);
        const int b = min(wx1, c.x + c.w);
        if (y<c.y || y>=c.y + c.h || a>=b)
           continue;

        hugeBlurCopyPixels(dst + (INT64)(x - wx0) * j.winBpc, row + (INT64)x * j.bpc, a - x, j.bpc, j.winBpc);
        hugeBlurCopyPixels(dst + (INT64)(a - wx0) * j.winBpc, c.data + (INT64)(y - c.y) * c.stride + (INT64)(a - c.x) * j.bpc, b - a, j.bpc, j.winBpc);
        x = b;
    }
    hugeBlurCopyPixels(dst + (INT64)(x - wx0) * j.winBpc, row + (INT64)x * j.bpc, wx1 - x, j.bpc, j.winBpc);
}

static void hugeBlurCommitPending(HugeBlurJob &j, const INT64 lineStride) {
    const INT64 o = (j.byColumns==1) ? (INT64)(j.pendY - j.y1) * lineStride : (INT64)(j.pendX - j.x1) * j.bpc;
    hugeBlurCopyRect(j.lineCarry.data() + o, lineStride, j.pending.data(), (INT64)j.pendW * j.bpc, (INT64)j.pendW * j.bpc, j.pendH);
}

// the colour adjustments of AdjustImageColorsPrecise(), on one pixel
static QPV_FORCEINLINE void hugeBlurAdjustColors(const AdjustColorsFXplan &p, RGBAColor &c, const int bpp) {
    if (bpp==32)
    {
       if (p.skipZeroAlpha && c.a==0)
          return;
       c.a = p.aLUT[c.a];
    }

    if (p.lutPath)
    {
       const int q[3] = {c.b, c.g, c.r};
       c.b = p.chanLUT[0][p.chanSwap ? q[p.swapIdx] : q[0]];
       c.g = p.chanLUT[1][p.chanSwap ? q[p.swapIdx] : q[1]];
       c.r = p.chanLUT[2][p.chanSwap ? q[p.swapIdx] : q[2]];
    } else
    {
       const OutRGB o = p.pixelRGB<true>(c.r, c.g, c.b);
       c.b = o.b;
       c.g = o.g;
       c.r = o.r;
    }
}

static void hugeBlurFilter(HugeBlurJob &j, const int wx0, const int wy0, const int ww, const int wh, const int cx, const int cy, const int cw, const int ch) {
    unsigned char *win = j.window.data();
    const INT64 stride = (INT64)ww * j.winBpc;
    QPV_DBG("hugeBlurFilter: " + std::string((j.modus==8) ? "dissolve" : (j.cellX*j.cellY>1) ? "reduced copy" : (j.modus==3 && j.avg>=7) ? "QPV median" : "OpenCV") + " | window " + std::to_string(ww) + " x " + std::to_string(wh) + " | premultiply = " + std::to_string(j.premultiply));
    if (j.modus==8)
    {
       if (dissolveBitmapSeeded((int*)win, (int*)j.window2.data(), ww, wh, j.kx, j.ky, j.seed, wx0, wy0)!=1)
          throw std::bad_alloc();
       return;
    }

    if (j.premultiply==1)
       gdipPremultiplyRows(win, stride, win, stride, ww, wh);

    cv::Mat image(wh, ww, (j.winBpc==4) ? CV_8UC4 : CV_8UC3, win, (size_t)stride);
    if (j.cellX*j.cellY>1)
       gaussianBlurReduced(win, stride, j.winBpc, wx0, wy0, j.w, j.h, cx, cy, cw, ch, j.cellX, j.cellY, j.tapsX, j.tapsY);
    else
       openCVblurMat(image, j.kx, j.ky, j.avg, j.modus, j.circle);
    if (j.premultiply==1)
    {
       #pragma omp parallel for schedule(static)
       for (int y = cy; y < cy + ch; y++)
           WICunpremultiplyBGRA(win + (INT64)y * stride + (INT64)cx * 4, cw, 1, (UINT)stride);
    }
}

static void hugeBlurWriteBack(const HugeBlurJob &j, const int tx0, const int ty0, const int tx1, const int ty1, const int wx0, const int wy0, const INT64 winStride) {
    const unsigned char *filtered = (j.modus==8) ? j.window2.data() : j.window.data();
    const int fbpp = j.winBpc * 8;
    const int maskOpacity = 255 - j.opacity;
    AdjustColorsFXplan plan = {};
    if (j.fx==1)
       buildAdjustColorsFXplan(plan, 255, j.invertColors, j.altSat, j.saturation, j.altBright, j.brightness, 0, j.contrast, 0, 0, 0, j.hue, 0, 0, 0, 300, 0, 0, 0, 0, -1, -1, -1, -1, 0, j.linearGamma, j.noClamping, 65535, 0, 0);

    #pragma omp parallel for schedule(dynamic)
    for (int y = ty0; y < ty1; y++)
    {
        unsigned char *row = j.bits + (INT64)y * j.stride;
        const unsigned char *frow = filtered + (INT64)(y - wy0) * winStride;
        for (int x = tx0; x < tx1; x++)
        {
            if (clipMaskFilter(x, y, NULL, 0)==1)
               continue;

            RGBAColor Orgb = readBGRA(frow + (INT64)(x - wx0) * j.winBpc, fbpp);
            if (j.fx==1)
               hugeBlurAdjustColors(plan, Orgb, j.bpp);

            unsigned char *px = row + (INT64)x * j.bpc;
            const RGBAColor Brgb = readBGRA(px, j.bpp);
            writeBGRA(px, CalculateNewBlendModes(Orgb, Brgb, j.blendMode, j.flipLayers, j.linearGamma, j.keepAlpha, j.bpp, maskOpacity), j.bpp);
        }
    }
}

static void hugeBlurTile(HugeBlurJob &j) {
    j.stage = "buffers";
    if (j.window.empty())
    {
       INT64 s[5];
       hugeBlurBufferSizes(j, s);
       j.window.resize((size_t)s[0]);
       j.window2.resize((size_t)s[1]);
       j.lineCarry.resize((size_t)s[2]);
       j.stepCarry.resize((size_t)s[3]);
       j.pending.resize((size_t)s[4]);
    }

    const int steps = (j.byColumns==1) ? j.tilesY : j.tilesX;
    const int lines = (j.byColumns==1) ? j.tilesX : j.tilesY;
    const int line = j.next / steps;
    const int step = j.next % steps;
    const int tx0 = j.x1 + ((j.byColumns==1) ? line : step) * j.side;
    const int ty0 = j.y1 + ((j.byColumns==1) ? step : line) * j.side;
    const int tx1 = min(j.x2, tx0 + j.side);
    const int ty1 = min(j.y2, ty0 + j.side);
    const int wx0 = max(0, tx0 - j.hx);
    const int wy0 = max(0, ty0 - j.hy);
    const int wx1 = min(j.w, tx1 + j.hx);
    const int wy1 = min(j.h, ty1 + j.hy);
    const INT64 winStride = (INT64)(wx1 - wx0) * j.winBpc;
    const INT64 lineStride = (INT64)((j.byColumns==1) ? j.hx : j.x2 - j.x1) * j.bpc;
    QPV_DBG("hugeBlurTile " + std::to_string(j.next) + ": tile " + std::to_string(tx0) + "," + std::to_string(ty0) + " - " + std::to_string(tx1) + "," + std::to_string(ty1) + " | window " + std::to_string(wx0) + "," + std::to_string(wy0) + " - " + std::to_string(wx1) + "," + std::to_string(wy1) + " | line " + std::to_string(line) + " | step " + std::to_string(step));

    // the side is at least the halo: a window reaches only into the previous tile and the previous line
    HugeBlurRect carry[2];
    int n = 0;
    if (line>0)
       carry[n++] = (j.byColumns==1) ? HugeBlurRect{j.lineCarry.data(), lineStride, tx0 - j.hx, j.y1, j.hx, j.y2 - j.y1}
                                     : HugeBlurRect{j.lineCarry.data(), lineStride, j.x1, ty0 - j.hy, j.x2 - j.x1, j.hy};
    if (step>0)
       carry[n++] = (j.byColumns==1) ? HugeBlurRect{j.stepCarry.data(), (INT64)(tx1 - tx0) * j.bpc, tx0, ty0 - j.hy, tx1 - tx0, j.hy}
                                     : HugeBlurRect{j.stepCarry.data(), (INT64)j.hx * j.bpc, tx0 - j.hx, ty0, j.hx, ty1 - ty0};

    unsigned char *win = j.window.data();
    j.stage = "gather";
    #pragma omp parallel for schedule(static)
    for (int y = wy0; y < wy1; y++)
        hugeBlurGatherRow(j, carry, n, y, wx0, wx1, win + (INT64)(y - wy0) * winStride);

    j.stage = "carries";
    if (line<lines - 1)
    {
       if (step>0)
          hugeBlurCommitPending(j, lineStride);

       j.pendX = (j.byColumns==1) ? tx1 - j.hx : tx0;
       j.pendY = (j.byColumns==1) ? ty0 : ty1 - j.hy;
       j.pendW = (j.byColumns==1) ? j.hx : tx1 - tx0;
       j.pendH = (j.byColumns==1) ? ty1 - ty0 : j.hy;
       hugeBlurCopyRect(j.pending.data(), (INT64)j.pendW * j.bpc, j.bits + (INT64)j.pendY * j.stride + (INT64)j.pendX * j.bpc, j.stride, (INT64)j.pendW * j.bpc, j.pendH);
    }

    if (step<steps - 1)
    {
       if (j.byColumns==1)
          hugeBlurCopyRect(j.stepCarry.data(), (INT64)(tx1 - tx0) * j.bpc, j.bits + (INT64)(ty1 - j.hy) * j.stride + (INT64)tx0 * j.bpc, j.stride, (INT64)(tx1 - tx0) * j.bpc, j.hy);
       else
          hugeBlurCopyRect(j.stepCarry.data(), (INT64)j.hx * j.bpc, j.bits + (INT64)ty0 * j.stride + (INT64)(tx1 - j.hx) * j.bpc, j.stride, (INT64)j.hx * j.bpc, ty1 - ty0);
    }

    j.stage = "filter";
    hugeBlurFilter(j, wx0, wy0, wx1 - wx0, wy1 - wy0, tx0 - wx0, ty0 - wy0, tx1 - tx0, ty1 - ty0);
    j.stage = "write-back";
    hugeBlurWriteBack(j, tx0, ty0, tx1, ty1, wx0, wy0, winStride);
    if (step==steps - 1 && line<lines - 1)
       hugeBlurCommitPending(j, lineStride);
}

DLL_API int DLL_CALLCONV BlurHugeBitmapEnd() {
    hugeBlur = HugeBlurJob();
    return 1;
}

// x1..y2: the box to blur, in buffer rows; modus: as openCVblurFilters(), 8 = dissolve, its radii as intensities;
// tileSide: the tile side, raised to 3 x the halo when smaller, and rounded up to 64;
// returns the tile count, 0 on bad arguments; info[0..3]: bytes the tiles allocate, tile side, halo X and Y
DLL_API int DLL_CALLCONV BlurHugeBitmapBegin(unsigned char *imageData, int w, int h, int Stride, int bpp, int x1, int y1, int x2, int y2, int modus, int intensityX, int intensityY, int circle, int opacity, int blendMode, int flipLayers, int keepAlpha, int linearGamma, int fx, int invertColors, int altSat, int saturation, int altBright, int brightness, int contrast, int hue, int noClamping, INT64 *info, int tileSide) {
    BlurHugeBitmapEnd();
    x1 = max(0, x1);
    y1 = max(0, y1);
    x2 = min(w, x2);
    y2 = min(h, y2);
    if (imageData==NULL || (bpp!=24 && bpp!=32) || x1>=x2 || y1>=y2 || modus<0 || modus>8 || intensityX<0 || intensityY<0 || tileSide<1)
    {
       QPV_DBG("BlurHugeBitmapBegin: refused | bpp = " + std::to_string(bpp) + " | box = " + std::to_string(x1) + "," + std::to_string(y1) + " - " + std::to_string(x2) + "," + std::to_string(y2) + " | modus = " + std::to_string(modus) + " | intensities = " + std::to_string(intensityX) + " x " + std::to_string(intensityY) + " | tile side = " + std::to_string(tileSide));
       return 0;
    }

    HugeBlurJob &j = hugeBlur;
    j.kx = intensityX;
    j.ky = intensityY;
    if (modus==8)
    {
       // the dissolve takes pixels up to its radius away
       j.hx = max(1, j.kx);
       j.hy = max(1, j.ky);
    } else
    {
       openCVblurKernel(j.kx, j.ky, j.avg);
       // opening and closing filter twice
       const int f = (modus==6 || modus==7) ? 2 : 1;
       j.hx = (modus==3) ? j.avg/2 : (j.kx/2) * f;
       j.hy = (modus==3) ? j.avg/2 : (j.ky/2) * f;
       double sigma;
       if (modus==2 && gaussianReducedCells(j.kx, j.ky, sigma, j.cellX, j.cellY)==1)
       {
          gaussianReducedTaps(j.tapsX, sigma, j.cellX, j.kx/2);
          gaussianReducedTaps(j.tapsY, sigma, j.cellY, j.ky/2);
          // the bilinear steps read a cell further, and a tile's first and last cells start up to a cell off
          j.hx = ((int)j.tapsX.size()/2 + 2)*j.cellX;
          j.hy = ((int)j.tapsY.size()/2 + 2)*j.cellY;
       }
    }

    const INT64 boxW = x2 - x1;
    const INT64 boxH = y2 - y1;
    j.side = (max(tileSide, 3 * max(j.hx, j.hy)) + 63) & ~63;
    // the line carry runs along the shorter side
    j.byColumns = ((INT64)j.hx * boxH < (INT64)j.hy * boxW) ? 1 : 0;
    j.tilesX = (int)((boxW + j.side - 1) / j.side);
    j.tilesY = (int)((boxH + j.side - 1) / j.side);
    j.bits = imageData;
    j.stride = Stride;
    j.w = w;
    j.h = h;
    j.bpp = bpp;
    j.bpc = bpp/8;
    j.winBpc = (modus==8) ? 4 : j.bpc;
    j.x1 = x1;
    j.y1 = y1;
    j.x2 = x2;
    j.y2 = y2;
    j.modus = modus;
    j.circle = circle;
    j.opacity = opacity;
    j.blendMode = blendMode;
    j.flipLayers = flipLayers;
    j.keepAlpha = keepAlpha;
    j.linearGamma = linearGamma;
    j.fx = fx;
    j.invertColors = invertColors;
    j.altSat = altSat;
    j.saturation = saturation;
    j.altBright = altBright;
    j.brightness = brightness;
    j.contrast = contrast;
    j.hue = hue;
    j.noClamping = noClamping;
    time_t nTime;
    time(&nTime);
    j.seed = (unsigned int)nTime;
    if (bpp==32 && modus<8)
    {
       // decided once, as openCVblurFilters() does, on every pixel the windows read
       const int ax = max(0, x1 - j.hx);
       const int ay = max(0, y1 - j.hy);
       const unsigned char *first = imageData + (INT64)ay * Stride + (INT64)ax * 4;
       j.premultiply = gdipRowsAlphaNot(first, Stride, min(w, x2 + j.hx) - ax, min(h, y2 + j.hy) - ay, first[3]);
    }

    if (info!=NULL)
    {
       INT64 s[5];
       hugeBlurBufferSizes(j, s);
       // and the dissolve's map of the pixels taken
       info[0] = s[0] + s[1] + s[2] + s[3] + s[4] + s[1]/32;
       if (j.cellX*j.cellY>1)
       {
          // and the reduced copy's cells of a window, blurred along the rows
          const INT64 cellsX = (min((INT64)j.side, boxW) + j.cellX - 1)/j.cellX + 2;
          const INT64 cellsY = (min((INT64)j.side, boxH) + 2*j.hy + j.cellY - 1)/j.cellY + 2;
          info[0] += cellsX*cellsY*j.winBpc*4;
       }
       info[1] = j.side;
       info[2] = j.hx;
       info[3] = j.hy;
    }

    QPV_DBG("BlurHugeBitmapBegin: tiles = " + std::to_string(j.tilesX) + " x " + std::to_string(j.tilesY) + " | side = " + std::to_string(j.side) + " | halo = " + std::to_string(j.hx) + " x " + std::to_string(j.hy) + " | by columns = " + std::to_string(j.byColumns) + " | premultiply = " + std::to_string(j.premultiply) + " | modus = " + std::to_string(modus) + " | kernel = " + std::to_string(j.kx) + " x " + std::to_string(j.ky) + " (median " + std::to_string(j.avg) + ") | cells = " + std::to_string(j.cellX) + " x " + std::to_string(j.cellY) + " | bpp = " + std::to_string(bpp) + " | box = " + std::to_string(x1) + "," + std::to_string(y1) + " - " + std::to_string(x2) + "," + std::to_string(y2) + " | image = " + std::to_string(w) + " x " + std::to_string(h) + " | bytes = " + std::to_string((info!=NULL) ? info[0] : 0) + " | threads = " + std::to_string(omp_get_max_threads()));
    return j.tilesX * j.tilesY;
}

// blurs tile [index], in the order the tiles were planned: 1 done, 0 failed [out of memory], -1 out of turn
DLL_API int DLL_CALLCONV BlurHugeBitmapTile(int index) {
    HugeBlurJob &j = hugeBlur;
    if (j.bits==NULL || index!=j.next || index>=j.tilesX * j.tilesY)
    {
       QPV_DBG("BlurHugeBitmapTile " + std::to_string(index) + ": out of turn | next = " + std::to_string(j.next) + " | tiles = " + std::to_string(j.tilesX * j.tilesY));
       return -1;
    }

    const auto started = std::chrono::steady_clock::now();
    try
    {
       hugeBlurTile(j);
    } catch (const std::exception &e)
    {
       QPV_DBG("BlurHugeBitmapTile " + std::to_string(index) + " failed at " + j.stage + ": " + e.what());
       return 0;
    } catch (...)
    {
       QPV_DBG("BlurHugeBitmapTile " + std::to_string(index) + " failed at " + j.stage + ": unknown exception");
       return 0;
    }

    QPV_DBG("BlurHugeBitmapTile " + std::to_string(index) + " done in " + std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count()) + " ms");
    j.next++;
    return 1;
}

DLL_API int DLL_CALLCONV openCVresizeBitmapExtended(unsigned char *imageData, unsigned char *otherData, int w, int h, int Stride, int rx, int ry, int rw, int rh, int nw, int nh, int mStride, int bpp, int interpolation) {
  int clr;
  if (bpp==24)
     clr = CV_8UC3;
  else if (bpp==32)
     clr = CV_8UC4;
  else if (bpp==48)
     clr = CV_16UC3;
  else if (bpp==64)
     clr = CV_16UC4;
  else if (bpp==96)
     clr = CV_32FC3;
  else if (bpp==128)
     clr = CV_32FC4;
  else return 0;

  cv::Mat image(h, w, clr, imageData, Stride);
  cv::Mat other(nh, nw, clr, otherData, mStride);

  cv::Rect subRect(rx, ry, rw, rh);
  subRect.x = min( max(0, subRect.x), w - 1);
  subRect.y = min( max(0, subRect.y), h - 1);
  subRect.width = min(subRect.width, image.cols - subRect.x);
  subRect.height = min(subRect.height, image.rows - subRect.y);
  cv::Mat cropped = image(subRect);

  try
  {
      cv::resize(cropped, other, cv::Size(nw, nh), 0, 0, interpolation);
  } catch (const cv::Exception &e)
  {
      QPV_DBG("OpenCV: error attempting to resize bitmap in openCVresizeBitmapExtended: " + std::to_string(w) + " x " + std::to_string(h) + " to " + std::to_string(rw) + " x " + std::to_string(rh));
      QPV_DBG( e.what() );
      return 0;
  }
  return 1;
}

// gives a fixed core, along their middle, to the parts nowhere wider than the reach, or else they could vanish; the small ones are left out;
// inner is the distance to the border of the parts, zero outside
static void maskKeepThinParts(const cv::Mat &inner, cv::Mat &labels, const double reach, const int coreLabel) {
    cv::Mat parts, stats, centres, widest;
    const int count = cv::connectedComponentsWithStats(inner>0, parts, stats, centres, 8, CV_32S);
    const double least = cv::countNonZero(inner)/20.0;
    std::vector<unsigned char> isThin(count, 0);
    for (int i = 1; i < count; i++)
        isThin[i] = (stats.at<int>(i, cv::CC_STAT_AREA)>=least) ? 1 : 0;

    for (int pass = 0; pass < 2; pass++)
    {
        for (int y = 0; y < inner.rows; y++)
        {
            const int *part = parts.ptr<int>(y);
            const float *depth = inner.ptr<float>(y);
            const float *local = pass ? widest.ptr<float>(y) : NULL;
            unsigned char *label = labels.ptr<unsigned char>(y);
            for (int x = 0; x < inner.cols; x++)
            {
                if (pass==0 && depth[x]>reach)
                   isThin[part[x]] = 0;
                else if (pass==1 && isThin[part[x]] && depth[x]>local[x]*0.6f)
                   label[x] = (unsigned char)coreLabel;
            }
        }

        const int side = 2*cvCeil(reach) + 1;
        if (pass==0)
           cv::dilate(inner, widest, cv::getStructuringElement(cv::MORPH_RECT, cv::Size(side, side)));
    }
}

// moves the borders of the white areas to the edges of the image, within reach pixels, by grab cut on a copy of 0.4 megapixels
// at most; returns the scale of the copy
static double maskGrabCut(const cv::Mat &image, cv::Mat &white, const double reach) {
    const double k = min(1.0, sqrt(400000.0/image.total()));
    const double r = max(2.0, reach*k);
    cv::Mat img, bin, inner, outer, bgModel, fgModel;
    cv::resize(image, img, cv::Size(), k, k, cv::INTER_AREA);
    cv::resize(white, bin, img.size(), 0, 0, cv::INTER_AREA);
    bin = bin > 127;
    const int n = cv::countNonZero(bin);
    if (n==0 || n==(int)bin.total())
       return k;

    cv::distanceTransform(bin, inner, cv::DIST_L2, 3);
    cv::distanceTransform(~bin, outer, cv::DIST_L2, 3);
    cv::Mat labels(bin.size(), CV_8UC1, cv::Scalar(cv::GC_BGD));
    labels.setTo(cv::GC_PR_BGD, outer<=r);
    labels.setTo(cv::GC_PR_FGD, bin);
    labels.setTo(cv::GC_FGD, inner>r);
    maskKeepThinParts(inner, labels, r, cv::GC_FGD);
    maskKeepThinParts(outer, labels, r, cv::GC_BGD);

    // the colours outside are learned from a frame of the same width around the area searched
    const int m = cvCeil(r);
    cv::Rect box = cv::boundingRect(outer<=r);
    box = cv::Rect(box.x - m, box.y - m, box.width + 2*m, box.height + 2*m) & cv::Rect(0, 0, img.cols, img.rows);
    cv::Mat part = labels(box).clone();
    if (cv::countNonZero(part & 1)==(int)part.total())
       return k;

    cv::RNG &rng = cv::theRNG();
    const uint64 rngState = rng.state;
    rng.state = 0xffffffff;       // the same outcome at every call
    cv::grabCut(img(box).clone(), part, cv::Rect(), bgModel, fgModel, 3, cv::GC_INIT_WITH_MASK);
    rng.state = rngState;

    bin.setTo(0);
    cv::Mat((part & 1) * 255).copyTo(bin(box));
    cv::resize(bin, white, white.size(), 0, 0, cv::INTER_LINEAR);
    white = white > 127;
    return k;
}

// moves the borders of the white areas to the nearest edges of the image, within reach pixels, by watershed
static void maskWatershed(const cv::Mat &image, cv::Mat &white, const int reach) {
    const int n = cv::countNonZero(white);
    if (n==0 || n==(int)white.total())
       return;

    cv::Mat inner, outer, img, widest;
    cv::distanceTransform(white, inner, cv::DIST_L2, 3);
    cv::distanceTransform(~white, outer, cv::DIST_L2, 3);
    cv::Rect box = cv::boundingRect(outer<=reach);
    box = cv::Rect(box.x - 2, box.y - 2, box.width + 4, box.height + 4) & cv::Rect(0, 0, image.cols, image.rows);
    inner = inner(box);
    outer = outer(box);
    cv::GaussianBlur(image(box), img, cv::Size(3, 3), 0);

    // parts thinner than the reach keep a marker along their middle
    const cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(2*reach + 1, 2*reach + 1));
    cv::Mat markers(box.size(), CV_32S, cv::Scalar(0));
    cv::dilate(outer, widest, kernel);
    markers.setTo(1, (outer>reach) | ((outer>0) & (outer>widest*0.6)));
    cv::dilate(inner, widest, kernel);
    markers.setTo(2, (inner>reach) | ((inner>0) & (inner>widest*0.6)));
    cv::watershed(img, markers);

    // the ridge between two areas belongs to the white one
    cv::Mat found = (markers==2), grown;
    cv::dilate(found, grown, cv::Mat());
    found.setTo(255, grown & (markers==-1));
    white.setTo(0);
    found.copyTo(white(box));
}

// the opacities painted on a grey mask, in ascending order: the darkest, the brightest and every other one that fills areas of its own;
// uniform receives the pixels found inside such areas
static std::vector<int> maskLevels(const cv::Mat &grey, cv::Mat &uniform) {
    double darkest, brightest;
    cv::minMaxLoc(grey, &darkest, &brightest);
    cv::Mat lowest, highest;
    cv::erode(grey, lowest, cv::Mat());
    cv::dilate(grey, highest, cv::Mat());
    uniform = (highest - lowest)<=2;

    int counts[256] = {0};
    for (int y = 0; y < grey.rows; y++)
    {
        const unsigned char *row = grey.ptr<unsigned char>(y), *inside = uniform.ptr<unsigned char>(y);
        for (int x = 0; x < grey.cols; x++)
            counts[row[x]] += inside[x] & 1;
    }

    std::vector<int> levels(1, (int)darkest);
    const double least = max(9.0, grey.total()/2000.0);
    for (int i = (int)darkest + 10; i < (int)brightest - 9; i++)
    {
        int around = 0, highestCount = 0;
        for (int k = -6; k <= 6; k++)
        {
            around += counts[i + k];
            highestCount = max(highestCount, counts[i + k]);
        }

        // a level stands out from its neighbours; the shades of a soft border do not
        const int own = counts[i - 1] + counts[i] + counts[i + 1];
        if (counts[i]==highestCount && own>=least && own>=0.6*around && i - levels.back()>6)
           levels.push_back(i);
    }

    if (brightest>darkest)
       levels.push_back((int)brightest);
    return levels;
}

// moves the borders of the areas painted on a grey mask to the nearest edges of the image, within reach pixels; both bitmaps
// have the size w x h and 32 bits; the areas keep their opacities; returns 1, 0 when the mask has no borders, -1 on failure
DLL_API int DLL_CALLCONV SnapMaskToEdges(unsigned char *imageData, int Stride, unsigned char *maskData, int mStride, int w, int h, int reach) {
    try
    {
       cv::Mat mask(h, w, CV_8UC4, maskData, mStride);
       cv::Mat image, grey, uniform;
       cv::cvtColor(cv::Mat(h, w, CV_8UC4, imageData, Stride), image, cv::COLOR_BGRA2BGR);
       cv::extractChannel(mask, grey, 0);
       const std::vector<int> levels = maskLevels(grey, uniform);
       const int darkest = levels.front(), brightest = levels.back();
       if (brightest - darkest<20)
          return 0;

       const cv::Mat before = grey > (darkest + brightest)/2;
       cv::Mat white = before.clone();
       const double k = maskGrabCut(image, white, reach);
       if (k<1)       // the copy hides the edges within a few pixels of the full size
          maskWatershed(image, white, cvCeil(2.5/k));

       cv::Mat snapped(h, w, CV_8UC1, cv::Scalar(darkest));
       snapped.setTo(brightest, white);
       if (levels.size()>2)
       {
          // every pixel receives the opacity of the nearest area found on its side of the border
          cv::Mat known = (grey<=darkest + 9) | (grey>=brightest - 9), inside, distances, labels;
          cv::dilate(uniform, inside, cv::Mat());
          for (size_t i = 1; i + 1 < levels.size(); i++)
              known |= inside & (grey>=levels[i] - 2) & (grey<=levels[i] + 2);

          for (int side = 0; side < 2; side++)
          {
              const cv::Mat others = ~(known & (side ? before : ~before)), &target = side ? white : cv::Mat(~white);
              if (cv::countNonZero(others)==(int)others.total())
                 continue;

              cv::distanceTransform(others, distances, labels, cv::DIST_L2, 5, cv::DIST_LABEL_PIXEL);
              std::vector<unsigned char> opacities(1, 0);
              for (int y = 0; y < h; y++)
              {
                  const unsigned char *other = others.ptr<unsigned char>(y), *row = grey.ptr<unsigned char>(y);
                  const int *label = labels.ptr<int>(y);
                  for (int x = 0; x < w; x++)
                  {
                      if (other[x])
                         continue;
                      if (label[x]>=(int)opacities.size())
                         opacities.resize(label[x] + 1, 0);
                      opacities[label[x]] = row[x];
                  }
              }

              for (int y = 0; y < h; y++)
              {
                  const unsigned char *wanted = target.ptr<unsigned char>(y);
                  const int *label = labels.ptr<int>(y);
                  unsigned char *row = snapped.ptr<unsigned char>(y);
                  for (int x = 0; x < w; x++)
                  {
                      if (wanted[x])
                         row[x] = opacities[label[x]];
                  }
              }
          }
       }

       cv::GaussianBlur(snapped, snapped, cv::Size(3, 3), 0);
       cv::Mat alpha;
       cv::extractChannel(mask, alpha, 3);
       cv::merge(std::vector<cv::Mat>{snapped, snapped, snapped, alpha}, mask);
       return 1;
    } catch (const std::exception &e)
    {
       QPV_DBG("SnapMaskToEdges failed: " + std::string(e.what()) + " | " + std::to_string(w) + " x " + std::to_string(h));
       return -1;
    }
}

// removes from a grey mask of 32 bits the islands and the holes of less than minArea pixels, among the areas of every opacity;
// returns how many were removed, -1 on failure
DLL_API int DLL_CALLCONV RemoveMaskSpecks(unsigned char *maskData, int mStride, int w, int h, int minArea) {
    try
    {
       cv::Mat mask(h, w, CV_8UC4, maskData, mStride);
       cv::Mat grey, uniform, labels, stats, centres;
       cv::extractChannel(mask, grey, 0);
       const std::vector<int> levels = maskLevels(grey, uniform);
       const int steps = (int)levels.size() - 1;
       int removed = 0;
       for (int i = 0; i < 2*steps; i++)
       {
           // islands brighter than each level first, from the darkest one, then the holes, from the brightest
           const bool holes = (i>=steps);
           const int level = levels[holes ? 2*steps - i : i];
           const cv::Mat found = holes ? cv::Mat(grey<level - 2) : cv::Mat(grey>level + 2);
           const int count = cv::connectedComponentsWithStats(found, labels, stats, centres, holes ? 4 : 8, CV_32S);
           std::vector<unsigned char> isSpeck(count, 0);
           for (int k = 1; k < count; k++)
           {
               isSpeck[k] = (stats.at<int>(k, cv::CC_STAT_AREA)<minArea) ? 1 : 0;
               removed += isSpeck[k];
           }

           for (int y = 0; y < h; y++)
           {
               const int *label = labels.ptr<int>(y);
               unsigned char *row = grey.ptr<unsigned char>(y);
               for (int x = 0; x < w; x++)
               {
                   if (isSpeck[label[x]])
                      row[x] = (unsigned char)level;
               }
           }
       }

       cv::Mat alpha;
       cv::extractChannel(mask, alpha, 3);
       cv::merge(std::vector<cv::Mat>{grey, grey, grey, alpha}, mask);
       return removed;
    } catch (const std::exception &e)
    {
       QPV_DBG("RemoveMaskSpecks failed: " + std::string(e.what()) + " | " + std::to_string(w) + " x " + std::to_string(h));
       return -1;
    }
}

// 1 when a pixel of these 32-bit rows has another alpha than the one given
static int gdipRowsAlphaNot(const unsigned char *data, INT64 stride, int w, int h, int alpha) {
    int found = 0;
    const __m128i ref = _mm_set1_epi32((int)((unsigned int)alpha << 24));
    #pragma omp parallel for reduction(|:found)
    for (int y = 0; y < h; y++)
    {
        const unsigned char *row = data + (INT64)y * stride;
        __m128i acc = _mm_setzero_si128();
        int x = 0;
        for ( ; x + 4 <= w; x += 4)
            acc = _mm_or_si128(acc, _mm_xor_si128(_mm_loadu_si128((const __m128i*)(row + (INT64)x * 4)), ref));

        // bits 3, 7, 11 and 15: the alpha bytes of the four pixels
        int same = ((_mm_movemask_epi8(_mm_cmpeq_epi8(acc, _mm_setzero_si128())) & 0x8888)==0x8888) ? 1 : 0;
        for ( ; x < w; x++)
        {
            if (row[(INT64)x * 4 + 3]!=alpha)
               same = 0;
        }

        if (same==0)
           found |= 1;
    }
    return found;
}

// straight BGRA rows into premultiplied ones, rounded to nearest; dst may be src
static void gdipPremultiplyRows(const unsigned char *src, INT64 srcStride, unsigned char *dst, INT64 dstStride, int w, int h) {
    #pragma omp parallel for schedule(static)
    for (int y = 0; y < h; y++)
    {
        const unsigned char *s = src + (INT64)y * srcStride;
        unsigned char *d = dst + (INT64)y * dstStride;
        for (int x = 0; x < w; x++, s += 4, d += 4)
        {
            const unsigned int a = s[3];
            if (a==255)
            {
               d[0] = s[0];
               d[1] = s[1];
               d[2] = s[2];
               d[3] = 255;
            } else if (a==0)
            {
               d[0] = d[1] = d[2] = d[3] = 0;
            } else
            {
               d[0] = (unsigned char)((s[0] * a + 127u) / 255u);
               d[1] = (unsigned char)((s[1] * a + 127u) / 255u);
               d[2] = (unsigned char)((s[2] * a + 127u) / 255u);
               d[3] = (unsigned char)a;
            }
        }
    }
}

static void gdipOpaqueRows(unsigned char *data, INT64 stride, int w, int h) {
    #pragma omp parallel for schedule(static)
    for (int y = 0; y < h; y++)
    {
        unsigned char *row = data + (INT64)y * stride;
        for (int x = 0; x < w; x++)
            row[(INT64)x * 4 + 3] = 255;
    }
}

// no channel above its alpha, as a premultiplied pixel requires
static void gdipClampToAlpha(unsigned char *data, INT64 stride, int w, int h) {
    #pragma omp parallel for schedule(static)
    for (int y = 0; y < h; y++)
    {
        unsigned char *px = data + (INT64)y * stride;
        for (int x = 0; x < w; x++, px += 4)
        {
            const unsigned char a = px[3];
            if (px[0]>a)
               px[0] = a;
            if (px[1]>a)
               px[1] = a;
            if (px[2]>a)
               px[2] = a;
        }
    }
}

// The pixels of cur resized into dst [32-bit, premultiplied]. alphaKind: 0 = cur has no alpha,
// 1 = straight alpha, 2 = premultiplied; bottomUp=1: its rows are stored last to first.
static void gdipResizeToPremultiplied(cv::Mat cur, cv::Mat &dst, int interpolation, int alphaKind, int bottomUp) {
    const int nw = dst.cols, nh = dst.rows;
    int straightAlpha = (alphaKind==1) ? 1 : 0;
    if (straightAlpha==1 && gdipRowsAlphaNot(cur.data, (INT64)cur.step, cur.cols, cur.rows, 255)==0)
       alphaKind = straightAlpha = 0;

    // exact halvings ahead of an area reduction: the x2 case is by far the fastest one cv::resize() has;
    // an odd last column or row of the image is left out, which is under one pixel of the result
    while (interpolation==cv::INTER_AREA && cur.cols>=nw*2 && cur.rows>=nh*2)
    {
        const int hw = cur.cols/2, hh = cur.rows/2;
        const int firstRow = (bottomUp==1) ? cur.rows - hh*2 : 0;
        cv::Mat half(hh, hw, cur.type());
        if (straightAlpha==1)
        {
           // premultiplied band by band: the only full-size copy is the halved one
           const int bandRows = 128;
           cv::Mat band(bandRows, hw*2, cur.type());
           for (int y = 0; y < hh*2; y += bandRows)
           {
               const int rows = min(bandRows, hh*2 - y);
               gdipPremultiplyRows(cur.data + (INT64)(firstRow + y) * (INT64)cur.step, (INT64)cur.step, band.data, (INT64)band.step, hw*2, rows);
               cv::Mat bandPart = band(cv::Rect(0, 0, hw*2, rows));
               cv::Mat halfPart = half(cv::Rect(0, y/2, hw, rows/2));
               cv::resize(bandPart, halfPart, halfPart.size(), 0, 0, cv::INTER_AREA);
           }
           straightAlpha = 0;
        } else
        {
           cv::Mat evenPart = cur(cv::Rect(0, firstRow, hw*2, hh*2));
           cv::resize(evenPart, half, half.size(), 0, 0, cv::INTER_AREA);
        }
        cur = half;
    }

    // nearest neighbour and a same-size copy pick whole pixels, which can be premultiplied afterwards;
    // anything that mixes pixels needs them premultiplied beforehand
    const bool picksPixels = (interpolation==cv::INTER_NEAREST || interpolation==cv::INTER_NEAREST_EXACT || (cur.cols==nw && cur.rows==nh));
    if (straightAlpha==1 && !picksPixels)
    {
       cv::Mat premultiplied(cur.rows, cur.cols, cur.type());
       gdipPremultiplyRows(cur.data, (INT64)cur.step, premultiplied.data, (INT64)premultiplied.step, cur.cols, cur.rows);
       cur = premultiplied;
       straightAlpha = 0;
    }

    if (cur.channels()==3)
    {
       cv::Mat rgb(nh, nw, cur.type());
       cv::resize(cur, rgb, rgb.size(), 0, 0, interpolation);
       cv::cvtColor(rgb, dst, cv::COLOR_BGR2BGRA);
    } else
       cv::resize(cur, dst, dst.size(), 0, 0, interpolation);

    if (straightAlpha==1)
       gdipPremultiplyRows(dst.data, (INT64)dst.step, dst.data, (INT64)dst.step, nw, nh);
    else if (alphaKind!=0 && (interpolation==cv::INTER_CUBIC || interpolation==cv::INTER_LANCZOS4))
       gdipClampToAlpha(dst.data, (INT64)dst.step, nw, nh);    // their negative lobes overshoot
}

// The rect [rx, ry, rw, rh] of a GDI+ bitmap resized to nw x nh. The result is a new 32-PARGB bitmap,
// meant to be drawn. The bitmap is locked in its own pixel format: GDI+ converts nothing for 24-RGB,
// 32-RGB, 32-ARGB and 32-PARGB bitmaps. interpolation follows cv::resize(): 0 = nearest neighbour,
// 1 = linear, 2 = cubic, 3 = area, 4 = Lanczos, 5 = linear [bit exact], 6 = nearest neighbour on pixel centres.
DLL_API Gdiplus::GpBitmap* DLL_CALLCONV openCVresizeGdipBitmap(Gdiplus::GpBitmap *pBitmap, int rx, int ry, int rw, int rh, int nw, int nh, int interpolation) {
    if (pBitmap==NULL || nw<1 || nh<1)
       return NULL;

    // a metafile handed to GdipBitmapLockBits() would be read as if it were a bitmap
    Gdiplus::ImageType imgType = Gdiplus::ImageTypeUnknown;
    if (Gdiplus::DllExports::GdipGetImageType(pBitmap, &imgType)!=Gdiplus::Ok || imgType!=Gdiplus::ImageTypeBitmap)
       return NULL;

    UINT imgW = 0, imgH = 0;
    Gdiplus::PixelFormat srcFormat = 0;

    if (Gdiplus::DllExports::GdipGetImageWidth(pBitmap, &imgW)!=Gdiplus::Ok
    ||  Gdiplus::DllExports::GdipGetImageHeight(pBitmap, &imgH)!=Gdiplus::Ok
    ||  Gdiplus::DllExports::GdipGetImagePixelFormat(pBitmap, &srcFormat)!=Gdiplus::Ok
    ||  imgW<1 || imgH<1 || imgW>0x7FFFFFFFu || imgH>0x7FFFFFFFu)
       return NULL;

    rx = max(0, min(rx, (int)imgW - 1));
    ry = max(0, min(ry, (int)imgH - 1));
    if (rw<1 || rw>(int)imgW - rx)
       rw = (int)imgW - rx;
    if (rh<1 || rh>(int)imgH - ry)
       rh = (int)imgH - ry;
    if (interpolation<cv::INTER_NEAREST || interpolation>cv::INTER_NEAREST_EXACT)
       interpolation = cv::INTER_LINEAR;

    Gdiplus::PixelFormat lockFormat = srcFormat;
    if (srcFormat!=PixelFormat24bppRGB && srcFormat!=PixelFormat32bppRGB && srcFormat!=PixelFormat32bppARGB && srcFormat!=PixelFormat32bppPARGB)
    {
       // any other format is converted by GDI+ while locking
       if (srcFormat & PixelFormatPAlpha)
          lockFormat = PixelFormat32bppPARGB;
       else
          lockFormat = (srcFormat & (PixelFormatAlpha | PixelFormatIndexed)) ? PixelFormat32bppARGB : PixelFormat24bppRGB;
    }

    Gdiplus::BitmapData srcData;
    Gdiplus::Rect srcRect(rx, ry, rw, rh);
    if (Gdiplus::DllExports::GdipBitmapLockBits(pBitmap, &srcRect, Gdiplus::ImageLockModeRead, lockFormat, &srcData)!=Gdiplus::Ok)
    {
       QPV_DBG("openCVresizeGdipBitmap: failed to lock the bitmap");
       return NULL;
    }

    Gdiplus::GpBitmap *newBitmap = NULL;
    Gdiplus::BitmapData newData;
    int newLocked = 0, good = 0;
    try
    {
        Gdiplus::Rect newRect(0, 0, nw, nh);
        if (Gdiplus::DllExports::GdipCreateBitmapFromScan0(nw, nh, 0, PixelFormat32bppPARGB, NULL, &newBitmap)==Gdiplus::Ok && newBitmap!=NULL)
           newLocked = (Gdiplus::DllExports::GdipBitmapLockBits(newBitmap, &newRect, Gdiplus::ImageLockModeWrite, PixelFormat32bppPARGB, &newData)==Gdiplus::Ok) ? 1 : 0;

        if (newLocked==1 && newData.Stride>0 && srcData.Stride!=0)
        {
           // a negative stride means bottom-up rows: resized as a flipped image, flipped back at the end
           const bool bottomUp = (srcData.Stride<0);
           const INT64 srcStride = bottomUp ? -(INT64)srcData.Stride : (INT64)srcData.Stride;
           unsigned char *srcBase = (unsigned char*)srcData.Scan0 + (bottomUp ? (INT64)(rh - 1) * srcData.Stride : 0);
           cv::Mat src(rh, rw, (lockFormat==PixelFormat24bppRGB) ? CV_8UC3 : CV_8UC4, srcBase, (size_t)srcStride);
           cv::Mat dst(nh, nw, CV_8UC4, newData.Scan0, (size_t)newData.Stride);
           const int alphaKind = (lockFormat==PixelFormat32bppARGB) ? 1 : (lockFormat==PixelFormat32bppPARGB) ? 2 : 0;
           gdipResizeToPremultiplied(src, dst, interpolation, alphaKind, bottomUp ? 1 : 0);
           if (lockFormat==PixelFormat32bppRGB)
              gdipOpaqueRows(dst.data, (INT64)dst.step, nw, nh);
           if (bottomUp)
              cv::flip(dst, dst, 0);

           // cv::resize() must have written into the GDI+ buffer, not into one of its own
           good = (dst.data==(unsigned char*)newData.Scan0) ? 1 : 0;
        }
    } catch (...)
    {
        good = 0;
    }

    if (newLocked==1)
       Gdiplus::DllExports::GdipBitmapUnlockBits(newBitmap, &newData);
    Gdiplus::DllExports::GdipBitmapUnlockBits(pBitmap, &srcData);
    if (good!=1)
    {
       QPV_DBG("openCVresizeGdipBitmap: failed to resize " + std::to_string(rw) + " x " + std::to_string(rh) + " to " + std::to_string(nw) + " x " + std::to_string(nh));
       if (newBitmap!=NULL)
          Gdiplus::DllExports::GdipDisposeImage(newBitmap);
       newBitmap = NULL;
    }
    return newBitmap;
}

static int coreOpenCVapplyToneMappingAlgos(float* hdrData, int hStride, int width, int height, unsigned char* ldrData, int lStride, int algo, float paramA, float paramB, float paramC, float addExposure, int altModeExposure) {
// the tone-mapping algorithms do not give correct results with 4 channels [RGBA]

    // fnOutputDebug("openCVapplyToneMappingAlgos: hStride=" + std::to_string(hStride));
    cv::Mat hdrImage(height, width, CV_32FC3, hdrData, hStride);
    cv::Mat ldrFinal(height, width, CV_8UC3, ldrData, lStride);
    // fnOutputDebug("openCVapplyToneMappingAlgos: hdrStride=" + std::to_string(hdrImage.step) + " // ldrStride=" + std::to_string(ldrFinal.step));
    cv::Mat ldrImage;
    if (algo==0)
    {
       cv::Ptr<cv::TonemapDrago> Drago = cv::createTonemapDrago(paramA, paramB, paramC);
       Drago->process(hdrImage, ldrImage);
    } else if (algo==1)
    {
       cv::Ptr<cv::TonemapReinhard> reinhard = cv::createTonemapReinhard(paramA, paramB, paramC, 0);
       reinhard->process(hdrImage, ldrImage);
    } else if (algo==2)
    {
       cv::Ptr<cv::Tonemap> tnmp = cv::createTonemap(paramA);
       tnmp->process(hdrImage, ldrImage);
    } else
    {
       cv::Ptr<cv::TonemapMantiuk> mantiuk = cv::createTonemapMantiuk(paramA, paramB, paramC);
       mantiuk->process(hdrImage, ldrImage);
    }

    if (addExposure>0.002)
    {
       float p = (addExposure + 0.33f) * 3.0f;
       if (altModeExposure==1)
          cv::scaleAdd(hdrImage, addExposure, ldrImage, ldrImage);
       else if (p>1.001)
          cv::normalize(ldrImage, ldrImage, 0.0f, p, cv::NORM_MINMAX);
    }

    // fnOutputDebug("openCVapplyToneMappingAlgos: addExposure=" + std::to_string(addExposure));
    ldrImage = ldrImage * 255.0f;
    ldrImage.convertTo(ldrFinal, CV_8UC3);
    cv::cvtColor(ldrFinal, ldrFinal, cv::COLOR_RGB2BGR);
    return 1;
}

// nothing may be thrown out of an exported function, and the thumbnail pool calls this one directly:
// Drago asserts on an all-black image, and any of the algorithms can run out of memory
DLL_API int DLL_CALLCONV openCVapplyToneMappingAlgos(float* hdrData, int hStride, int width, int height, unsigned char* ldrData, int lStride, int algo, float paramA, float paramB, float paramC, float addExposure, int altModeExposure) {
    try
    {
        return coreOpenCVapplyToneMappingAlgos(hdrData, hStride, width, height, ldrData, lStride, algo, paramA, paramB, paramC, addExposure, altModeExposure);
    } catch (...)
    {
        return 0;
    }
}
