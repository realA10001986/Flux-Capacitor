/*
 * -------------------------------------------------------------------
 * CircuitSetup.us Flux Capacitor
 * (C) 2023-2027 Thomas Winischhofer (A10001986)
 * https://github.com/realA10001986/Flux-Capacitor
 * https://fc.out-a-ti.me
 * This code was written without the use of artificial intelligence.
 * 
 * Audio lib extensions
 *
 * -------------------------------------------------------------------
 * License: Modified MIT NON-AI
 * 
 * Permission is hereby granted, free of charge, to any person or entity
 * obtaining copy of this software and associated documentation files 
 * (the "Software"), to deal in the Software without restriction, including 
 * without limitation the rights to use, copy, modify, merge, publish, 
 * distribute, sublicense, and/or sell copies of the Software, and to 
 * permit persons to whom the Software is furnished to do so, subject to 
 * the following conditions:
 *
 * 1. The above copyright notice and this permission notice in its entirety 
 *    shall be included in all copies or substantial portions of the Software.
 *
 * 2. Links inside the Software pointing to the original source must not be
 *    changed or removed.
 *
 * 3. The Software and any modifications made to it may not be used for the
 *    purpose of training or improving machine learning algorithms, including
 *    but not limited to artificial intelligence, natural language processing, 
 *    or data mining. This condition applies to any derivatives, modifications, 
 *    or updates based on the Software code. Any usage of the Software in an 
 *    AI-training dataset is considered a breach of this License.
 *
 * 4. The Software may not be included in any dataset used for training or
 *    improving machine learning algorithms, including but not limited to 
 *    artificial intelligence, natural language processing, or data mining.
 *
 * 5. Any person or organization found to be in violation of these restrictions
 *    will be subject to legal action and may be held liable for any damages
 *    resulting from such use.
 * 
 * 6. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
 *    OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF 
 *    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. 
 *    IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY 
 *    CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, 
 *    TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE 
 *    SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include "fc_global.h"
#include "fc_audio_lib.h"

AudioFileSourceLoop::~AudioFileSourceLoop()
{
    if(f) f.close();
}

uint32_t AudioFileSourceLoop::read(void *data, uint32_t len)
{
    uint32_t glen = 0, rlen = len, g, p, l = 5;
    
    switch(ftype) {
    case 1:
        while(l--) {
            if(endPos) {
                if((p = f.position()) < endPos) {
                    g = f.read((uint8_t *)data, (p + len > endPos) ? endPos - p : len);
                } else g = 0;
            } else {
                g = f.read((uint8_t *)data, len);
            }
            glen += g;
            len  -= g;
            if(!doPlayLoop || !len) return glen;
            data = (void *)((uint8_t *)data + g);
            seek(startPos, SEEK_SET);
        }
        break;
    case 2:
        while(ftype && (len > glen)) {
            if(csegLen >= rlen) {
                csegLen -= rlen;
                g = c_read((uint8_t *)data, rlen);
            } else {
                g = c_read((uint8_t *)data, csegLen);
                seekNext();
            }
            data = (void *)((uint8_t *)data + g);
            glen += g;
            rlen -= g;
        }
    }

    return glen;
}

bool AudioFileSourceLoop::seek(int32_t pos, int dir)
{
    if(!f) return false;
    if(dir == SEEK_SET)      return f.seek(pos);
    else if(dir == SEEK_CUR) return f.seek(f.position() + pos);
    else if(dir == SEEK_END) return f.seek(f.size() + pos);
    return false;
}

bool AudioFileSourceLoop::open_c(const char *filename, const int16_t *segs)
{
    uint32_t temp[3];
    int32_t *ftoc;
    int gsi = *segs;
    int si = 0;

    if(toc) { free(toc); toc = NULL; }

    segIdx = segOIdx = *segs * 2;
    
    if((toc = (int32_t *)malloc(segIdx * 4))) {
        if(open(filename)) {
            if(read((uint8_t *)&temp[0], 12) == 12) {
                int16_t hsegi = (temp[2] >> 2) - 2;
                if((ftoc = (int32_t *)malloc(temp[2]))) {
                    if(read((uint8_t *)ftoc, temp[2]) == temp[2]) {
                        while(gsi) {
                            if(segs[gsi] > hsegi) break;
                            toc[si++] = ftoc[segs[gsi]] - ftoc[segs[gsi] + 1];
                            toc[si++] = ~ftoc[segs[gsi--]];
                        }
                        if(!gsi) {
                            free(ftoc);
                            ftype = 2;
                            if(seekNext()) return true;
                        }
                    }
                }
            }
            close();
        }
        if(toc) { free(toc); toc = NULL; }
    }
    return false;
}

bool AudioFileSourceLoop::seekNext()
{
    if(!segIdx || !toc) {
        if(!doPlayLoop || !toc) {
            csegLen = csegOLen = ftype = 0;
            return false;
        } else {
            segIdx = segOIdx;
        }
    }

    f.seek(toc[--segIdx]);
    
    csegOLen = csegLen = toc[--segIdx];

    return true;
}

uint32_t AudioFileSourceLoop::c_read(uint8_t *buf, uint32_t len)
{
    return (*c)(buf, f.read(buf, len), maxSegs);
}

// SD -----------------------------------------------

AudioFileSourceSDLoop::AudioFileSourceSDLoop()
{
}

/*
AudioFileSourceSDLoop::AudioFileSourceSDLoop(const char *filename)
{
    open(filename);
}
*/

bool AudioFileSourceSDLoop::open(const char *filename)
{
    f = SD.open(filename, FILE_READ);
    ftype = 1;
    startPos = endPos = 0;
    doPlayLoop = false;
    return f;
}

// FlashFS -------------------------------------------

AudioFileSourceFSLoop::AudioFileSourceFSLoop()
{
}

/*
AudioFileSourceFSLoop::AudioFileSourceFSLoop(const char *filename)
{
    open(filename);
}
*/

bool AudioFileSourceFSLoop::open(const char *filename)
{
    f = LittleFS.open(filename, FILE_READ);
    ftype = 1;
    startPos = endPos = 0;
    doPlayLoop = false;
    return f;
}
