import AppKit

// Same rook as public/icon.svg. iOS supplies the mask and rounded corners.
for (name, size) in [("Icon@2x",120), ("Icon@3x",180), ("IconPad",76), ("IconPad@2x",152)] {
    // Quartz requires word-aligned RGB pixels. Skip the fourth byte for opaque app icons.
    guard let ctx = CGContext(data: nil, width: size, height: size, bitsPerComponent: 8,
                              bytesPerRow: size * 4, space: CGColorSpaceCreateDeviceRGB(),
                              bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue)
    else { throw CocoaError(.fileWriteUnknown) }
    let scale = CGFloat(size)/64
    ctx.translateBy(x: 0, y: CGFloat(size))
    ctx.scaleBy(x: scale, y: -scale)
    ctx.setFillColor(red: 0.075, green: 0.075, blue: 0.075, alpha: 1)
    ctx.fill(CGRect(x:0,y:0,width:64,height:64))
    ctx.setFillColor(gray: 1, alpha: 1)
    ctx.move(to: CGPoint(x:12, y:11))
    for (x,y) in [(21,11),(21,19),(28,19),(28,11),(36,11),(36,19),(43,19),
                  (43,11),(52,11),(52,26),(44,32),(47,47),(17,47),(20,32),(12,26)] {
        ctx.addLine(to: CGPoint(x:x, y:y))
    }
    ctx.fillPath()
    ctx.fill(CGRect(x:12,y:49,width:40,height:6))
    ctx.setFillColor(red: 0.757, green: 0.243, blue: 0.314, alpha: 1)
    ctx.fill(CGRect(x:18,y:29,width:28,height:5))
    let url = URL(fileURLWithPath:CommandLine.arguments[1]).appendingPathComponent(name+".png")
    guard let image = ctx.makeImage(),
          let png = NSBitmapImageRep(cgImage: image).representation(using: .png, properties: [:])
    else { throw CocoaError(.fileWriteUnknown) }
    try png.write(to: url, options: .atomic)
}
