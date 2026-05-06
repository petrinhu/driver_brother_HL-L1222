// CUPS filter rastertobrother — converte PWG raster CUPS em stream Brother
// HL-L1222 (PJL + PCL Mode 1030 / Mode9 block format) na stdout.
//
// Pipeline CUPS: ... → pdftoraster → CUPS PWG raster (stdin) →
//   rastertobrother → /dev/usb/lp0 (backend USB).
//
// Argv (CUPS):
//   argv[1] job-id, argv[2] user, argv[3] title, argv[4] copies,
//   argv[5] options, argv[6] (opcional) input file.
//
// Para cada page: lê header PWG, instancia BrotherBlockEncoder com
// line_bytes = cupsBytesPerLine, processa raster linha-a-linha,
// emite begin_stream/process_chunk/end_stream do encoder.
//
// Multi-page: cada nova página reinicia o encoder mas o PJL header é
// emitido só uma vez. (Para a HL-L1222 simples, multi-page = N jobs PCL
// com form feeds; manter um único job PJL agrupando todas.)

#include "infra/encoders/BrotherBlockEncoder.hpp"

#include <cups/raster.h>
#include <fcntl.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace {

void write_all(const std::vector<std::uint8_t>& bytes) {
    if (bytes.empty()) return;
    std::fwrite(bytes.data(), 1, bytes.size(), stdout);
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc < 6 || argc > 7) {
        std::fprintf(stderr,
                     "Usage: %s job-id user title copies options [file]\n",
                     argv[0]);
        return 1;
    }

    int fd = 0;
    if (argc == 7) {
        fd = ::open(argv[6], O_RDONLY);
        if (fd < 0) {
            std::fprintf(stderr,
                         "ERROR: rastertobrother: open(%s) failed\n", argv[6]);
            return 1;
        }
    }

    cups_raster_t* ras = cupsRasterOpen(fd, CUPS_RASTER_READ);
    if (!ras) {
        std::fprintf(stderr,
                     "ERROR: rastertobrother: cupsRasterOpen failed\n");
        return 1;
    }

    const std::string job_name = argc > 3 ? argv[3] : "DRV_JOB";

    std::unique_ptr<BrotherBlockEncoder> encoder;
    cups_page_header2_t header;
    int page = 0;

    while (cupsRasterReadHeader2(ras, &header)) {
        if (header.cupsBitsPerPixel != 1
            || header.cupsBitsPerColor != 1
            || header.cupsNumColors != 1) {
            std::fprintf(stderr,
                         "ERROR: rastertobrother: unsupported raster (bpp=%u "
                         "bpc=%u nc=%u). HL-L1222 requires 1bpp mono.\n",
                         header.cupsBitsPerPixel, header.cupsBitsPerColor,
                         header.cupsNumColors);
            cupsRasterClose(ras);
            return 1;
        }

        const std::size_t line_bytes = header.cupsBytesPerLine;
        const std::size_t lines = header.cupsHeight;

        ++page;
        std::fprintf(stderr,
                     "INFO: rastertobrother: page %d  %ux%u  bpl=%zu  lines=%zu\n",
                     page, header.cupsWidth, header.cupsHeight, line_bytes, lines);

        if (!encoder) {
            encoder = std::make_unique<BrotherBlockEncoder>(line_bytes, job_name);
            write_all(encoder->begin_stream());
        }

        std::vector<std::uint8_t> line(line_bytes, 0);
        for (std::size_t i = 0; i < lines; ++i) {
            const auto read = cupsRasterReadPixels(ras, line.data(),
                                                   static_cast<unsigned>(line_bytes));
            if (read != line_bytes) {
                std::fprintf(stderr,
                             "ERROR: rastertobrother: short read line %zu\n", i);
                cupsRasterClose(ras);
                return 1;
            }
            write_all(encoder->process_chunk(line));
        }

        std::fprintf(stderr, "PAGE: %d 1\n", page);
    }

    if (encoder) {
        write_all(encoder->end_stream());
    } else {
        std::fprintf(stderr,
                     "ERROR: rastertobrother: no pages received\n");
        cupsRasterClose(ras);
        return 1;
    }

    cupsRasterClose(ras);
    std::fflush(stdout);
    return 0;
}
