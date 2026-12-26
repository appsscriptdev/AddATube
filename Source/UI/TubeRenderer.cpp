#include "TubeRenderer.h"
#include <algorithm>
#include <cmath>

namespace addatube
{

TubeRenderer::TubeRenderer()
{
    setOpaque(false);
}

void TubeRenderer::setTubeType(TubeType type)
{
    if (currentTube != type)
    {
        currentTube = type;
        rebuildStaticCache();
        repaint();
    }
}

void TubeRenderer::updateTelemetry(float saturation01, float heaterLevel, float blueGlow01, float dtSeconds)
{
    const float dt = std::clamp(dtSeconds, 0.001f, 0.1f);
    const float targetSat = std::clamp(saturation01, 0.0f, 1.0f);

    const float prevSat = smoothedSat;
    const float prevHeater = smoothedHeater;
    const float prevBlue = smoothedBlue;

    // Asymmetric thermal inertia: ~25 ms rise, ~180 ms decay
    const float tau = (targetSat > smoothedSat) ? 0.025f : 0.180f;
    const float alpha = 1.0f - std::exp(-dt / tau);
    smoothedSat += alpha * (targetSat - smoothedSat);

    const float alphaH = 1.0f - std::exp(-dt / 0.15f);
    smoothedHeater += alphaH * (std::clamp(heaterLevel, 0.3f, 1.2f) - smoothedHeater);
    smoothedBlue += alpha * (std::clamp(blueGlow01, 0.0f, 1.0f) - smoothedBlue);

    if (std::abs(smoothedSat - prevSat) > 0.0005f
        || std::abs(smoothedHeater - prevHeater) > 0.0005f
        || std::abs(smoothedBlue - prevBlue) > 0.0005f)
    {
        repaint();
    }
}

void TubeRenderer::setInstantGlowForSnapshot(float sat01, float heater01, float blue01)
{
    smoothedSat = std::clamp(sat01, 0.0f, 1.0f);
    smoothedHeater = std::clamp(heater01, 0.3f, 1.2f);
    smoothedBlue = std::clamp(blue01, 0.0f, 1.0f);
    repaint();
}

void TubeRenderer::resized()
{
    rebuildStaticCache();
}

TubeRenderer::AnchorGeometry TubeRenderer::computeGeometry(float width, float height) const
{
    const auto& vs = getTubeVisualSpec(currentTube);
    AnchorGeometry geo;

    const float glassW = width * vs.glassWidthRatio;
    const float glassH = height * vs.glassHeightRatio;
    const float baseH = height * vs.baseHeightRatio;
    const float totalH = glassH + baseH;

    const float cx = width * 0.5f;
    const float topY = (height - totalH) * 0.5f + height * 0.02f;

    geo.glassBounds = juce::Rectangle<float>(cx - glassW * 0.5f, topY, glassW, glassH);
    geo.baseBounds  = juce::Rectangle<float>(cx - glassW * 0.54f, topY + glassH - 4.0f, glassW * 1.08f, baseH);

    // Construct glass envelope silhouette
    juce::Path& p = geo.glassPath;
    const float gx = geo.glassBounds.getX();
    const float gy = geo.glassBounds.getY();
    const float gw = geo.glassBounds.getWidth();
    const float gh = geo.glassBounds.getHeight();
    const float gxR = gx + gw;
    const float gyB = gy + gh;

    if (vs.envelope == EnvelopeStyle::OctalShouldered)
    {
        // Classic ST / shouldered 5881 / 6L6WGB silhouette
        const float domeY = gy + gw * 0.36f;
        const float neckY = gy + gh * 0.24f;
        const float waistY = gy + gh * 0.42f;
        p.startNewSubPath(gx + gw * 0.06f, gyB);
        p.lineTo(gx + gw * 0.03f, waistY);
        p.cubicTo(gx + gw * 0.03f, neckY, gx + gw * 0.16f, gy + gw * 0.16f, cx - gw * 0.24f, gy + gw * 0.05f);
        p.quadraticTo(cx, gy - gw * 0.02f, cx + gw * 0.24f, gy + gw * 0.05f);
        p.cubicTo(gxR - gw * 0.16f, gy + gw * 0.16f, gxR - gw * 0.03f, neckY, gxR - gw * 0.03f, waistY);
        p.lineTo(gxR - gw * 0.06f, gyB);
        p.closeSubPath();
        juce::ignoreUnused(domeY);
    }
    else
    {
        const float rTop = gw * 0.48f;
        const float pipH = vs.hasTopPip ? (vs.envelope == EnvelopeStyle::SubminiatureSoviet ? gw * 0.42f : gw * 0.20f) : 0.0f;
        const float shoulderY = gy + pipH + rTop * 0.85f;

        p.startNewSubPath(gx + 2.0f, gyB);
        p.lineTo(gx, shoulderY);
        p.cubicTo(gx, gy + pipH + rTop * 0.15f, cx - gw * 0.28f, gy + pipH, cx - (vs.hasTopPip ? gw * 0.10f : 0.0f), gy + pipH);

        if (vs.hasTopPip)
        {
            p.lineTo(cx - gw * 0.05f, gy + pipH * 0.15f);
            p.quadraticTo(cx, gy, cx + gw * 0.05f, gy + pipH * 0.15f);
            p.lineTo(cx + gw * 0.10f, gy + pipH);
        }

        p.cubicTo(cx + gw * 0.28f, gy + pipH, gxR, gy + pipH + rTop * 0.15f, gxR, shoulderY);
        p.lineTo(gxR - 2.0f, gyB);
        p.closeSubPath();
    }

    geo.topFilament    = { cx, gy + gh * 0.26f };
    geo.bottomFilament = { cx, gy + gh * 0.79f };
    geo.centerCore     = { cx, gy + gh * 0.52f };

    if (vs.internals == InternalStyle::PowerAnodeVents)
    {
        geo.ventGlowPoints.push_back({ cx - gw * 0.16f, gy + gh * 0.44f });
        geo.ventGlowPoints.push_back({ cx + gw * 0.16f, gy + gh * 0.44f });
        geo.ventGlowPoints.push_back({ cx - gw * 0.16f, gy + gh * 0.60f });
        geo.ventGlowPoints.push_back({ cx + gw * 0.16f, gy + gh * 0.60f });
    }
    else if (vs.internals == InternalStyle::TwinDiodeCans)
    {
        geo.ventGlowPoints.push_back({ cx - gw * 0.17f, gy + gh * 0.52f });
        geo.ventGlowPoints.push_back({ cx + gw * 0.17f, gy + gh * 0.52f });
    }

    return geo;
}

void TubeRenderer::rebuildStaticCache()
{
    const int w = getWidth();
    const int h = getHeight();
    if (w <= 8 || h <= 8)
        return;

    if (w == cachedW && h == cachedH && cachedTube == currentTube && staticCache.isValid())
        return;

    cachedW = w;
    cachedH = h;
    cachedTube = currentTube;

    constexpr int scale = 2; // 2x Retina-crisp cache
    staticCache = juce::Image(juce::Image::ARGB, w * scale, h * scale, true);
    juce::Graphics g(staticCache);
    g.addTransform(juce::AffineTransform::scale(static_cast<float>(scale)));

    const auto& vs = getTubeVisualSpec(currentTube);
    const auto geo = computeGeometry(static_cast<float>(w), static_cast<float>(h));
    const auto& gb = geo.glassBounds;
    const auto& bb = geo.baseBounds;
    const float cx = gb.getCentreX();

    // 1. Draw Socket / Base
    if (vs.socket == SocketStyle::WireLeadCeramic)
    {
        // Visible tinned wire leads emerging from glass pinch seal down to ceramic terminal strip
        const float pinchTop = gb.getBottom() - 2.0f;
        const float stripY = bb.getY() + bb.getHeight() * 0.46f;
        const float stripH = bb.getHeight() * 0.44f;

        for (int i = -2; i <= 2; ++i)
        {
            const float lx = cx + static_cast<float>(i) * (gb.getWidth() * 0.16f);
            g.setColour(juce::Colour(0xff9aa0a8));
            g.drawLine(lx, pinchTop, lx * 0.98f + cx * 0.02f, stripY + 4.0f, 1.5f);
            // Brass eyelet
            g.setColour(juce::Colour(0xffb89448));
            g.fillEllipse(lx - 2.2f, stripY + 2.5f, 4.4f, 4.4f);
        }

        // Ceramic terminal block
        juce::Rectangle<float> block(cx - gb.getWidth() * 0.85f, stripY + 4.0f, gb.getWidth() * 1.70f, stripH);
        juce::ColourGradient cerGrad(juce::Colour(0xff2c2a28), block.getX(), block.getY(),
                                     juce::Colour(0xff141312), block.getRight(), block.getY(), false);
        cerGrad.addColour(0.35, juce::Colour(0xff3e3b37));
        g.setGradientFill(cerGrad);
        g.fillRoundedRectangle(block, 3.0f);
        g.setColour(juce::Colour(0x30ffffff));
        g.drawRoundedRectangle(block, 3.0f, 0.8f);
    }
    else if (vs.socket == SocketStyle::Ceramic9Pin || vs.socket == SocketStyle::Ceramic7Pin)
    {
        // Metallic socket collar + dark ceramic socket base + visible pin tips
        const float pinY = bb.getY() + bb.getHeight() * 0.42f;
        const int numPins = (vs.socket == SocketStyle::Ceramic9Pin) ? 7 : 5;
        for (int i = 0; i < numPins; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(numPins - 1) - 0.5f;
            const float px = cx + t * gb.getWidth() * 0.68f;
            juce::ColourGradient pinG(juce::Colour(0xffc9cfd6), px - 1.5f, bb.getY(),
                                      juce::Colour(0xff5a5e63), px + 1.5f, bb.getY(), false);
            g.setGradientFill(pinG);
            g.fillRoundedRectangle(px - 1.4f, bb.getY() + 2.0f, 2.8f, bb.getHeight() * 0.44f, 1.2f);
        }

        juce::Rectangle<float> collar(bb.getX() + 4.0f, pinY, bb.getWidth() - 8.0f, bb.getHeight() * 0.54f);
        juce::ColourGradient colGrad(juce::Colour(0xff1a1a1d), collar.getX(), collar.getY(),
                                     juce::Colour(0xff101012), collar.getRight(), collar.getY(), false);
        colGrad.addColour(0.30, juce::Colour(0xff3b3d42));
        colGrad.addColour(0.75, juce::Colour(0xff202125));
        g.setGradientFill(colGrad);
        g.fillRoundedRectangle(collar, 4.0f);

        g.setColour(juce::Colour(0x28ffffff));
        g.drawLine(collar.getX() + 4.0f, collar.getY() + 1.0f, collar.getRight() - 4.0f, collar.getY() + 1.0f, 1.0f);
    }
    else
    {
        // Octal Bakelite / Coin-Base
        const bool isBrown = (vs.socket == SocketStyle::BakeliteBrownOctal || vs.socket == SocketStyle::CoinBaseOctal);
        const juce::Colour darkBase  = isBrown ? juce::Colour(0xff21150e) : juce::Colour(0xff111114);
        const juce::Colour midBase   = isBrown ? juce::Colour(0xff4a2d1b) : juce::Colour(0xff292a2e);
        const juce::Colour hiBase    = isBrown ? juce::Colour(0xff6b4228) : juce::Colour(0xff3c3e44);

        juce::ColourGradient bakGrad(darkBase, bb.getX(), bb.getY(), darkBase, bb.getRight(), bb.getY(), false);
        bakGrad.addColour(0.28, hiBase);
        bakGrad.addColour(0.60, midBase);
        g.setGradientFill(bakGrad);
        g.fillRoundedRectangle(bb.withHeight(bb.getHeight() * 0.78f), 4.0f);

        // Coin base chrome rim for 5881
        if (vs.socket == SocketStyle::CoinBaseOctal)
        {
            g.setColour(juce::Colour(0xff8e949c));
            g.fillRoundedRectangle(bb.getX() - 2.0f, bb.getY(), bb.getWidth() + 4.0f, 5.0f, 2.0f);
        }

        // Center Bakelite guide spigot
        const float spigW = bb.getWidth() * 0.16f;
        g.setGradientFill(bakGrad);
        g.fillRoundedRectangle(cx - spigW * 0.5f, bb.getY() + bb.getHeight() * 0.72f, spigW, bb.getHeight() * 0.28f, 2.5f);

        // Subtle horizontal collar highlight
        g.setColour(juce::Colour(0x22ffffff));
        g.drawLine(bb.getX() + 4.0f, bb.getY() + 2.0f, bb.getRight() - 4.0f, bb.getY() + 2.0f, 1.0f);
    }

    // 2. Clip to Glass Interior
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(geo.glassPath);

        // Subtle dark glass body fill
        juce::ColourGradient glassFill(juce::Colour(0xff101116), gb.getX(), gb.getY(),
                                       juce::Colour(0xff070709), gb.getRight(), gb.getY(), false);
        glassFill.addColour(0.22, juce::Colour(0xff191b22));
        glassFill.addColour(0.85, juce::Colour(0xff0b0c10));
        g.setGradientFill(glassFill);
        g.fillPath(geo.glassPath);

        // Chrome/Silver Getter Flash
        if (vs.hasTopGetter)
        {
            const float getH = gb.getHeight() * 0.22f;
            juce::ColourGradient getGrad(juce::Colour(0xd09ea6b2), cx, gb.getY(),
                                         juce::Colour(0x00101216), cx, gb.getY() + getH, false);
            getGrad.addColour(0.45, juce::Colour(0x904e545e));
            g.setGradientFill(getGrad);
            g.fillRect(gb.getX(), gb.getY(), gb.getWidth(), getH);
        }
        if (vs.hasSideGetter)
        {
            juce::ColourGradient sideG(juce::Colour(0xb07c828d), gb.getRight(), gb.getCentreY(),
                                       juce::Colour(0x00101216), gb.getRight() - gb.getWidth() * 0.42f, gb.getCentreY(), false);
            g.setGradientFill(sideG);
            g.fillEllipse(gb.getRight() - gb.getWidth() * 0.48f, gb.getY() + gb.getHeight() * 0.12f,
                          gb.getWidth() * 0.55f, gb.getHeight() * 0.42f);
        }

        // Internal Support Rods
        const float topMicaY = gb.getY() + gb.getHeight() * 0.25f;
        const float botMicaY = gb.getY() + gb.getHeight() * 0.80f;
        const float rodOffX = gb.getWidth() * 0.28f;
        g.setColour(juce::Colour(0xff52565e));
        g.drawLine(cx - rodOffX, topMicaY - 10.0f, cx - rodOffX, gb.getBottom(), 1.6f);
        g.drawLine(cx + rodOffX, topMicaY - 10.0f, cx + rodOffX, gb.getBottom(), 1.6f);

        // Internal Anode / Plate Structure
        const float plateTop = topMicaY + 4.0f;
        const float plateBot = botMicaY - 4.0f;
        const float plateH = plateBot - plateTop;
        const float plateW = gb.getWidth() * 0.54f;
        const juce::Rectangle<float> plateRect(cx - plateW * 0.5f, plateTop, plateW, plateH);

        const juce::Colour metalDark = juce::Colour(0xff1b1c20).interpolatedWith(juce::Colour(0xff121110), vs.anodeFinishWarmth);
        const juce::Colour metalMid  = juce::Colour(0xff3e424a).interpolatedWith(juce::Colour(0xff2a292b), vs.anodeFinishWarmth);
        const juce::Colour metalHi   = juce::Colour(0xff6b727d).interpolatedWith(juce::Colour(0xff4c4c50), vs.anodeFinishWarmth);

        auto drawMetallicBox = [&](juce::Rectangle<float> r)
        {
            juce::ColourGradient pg(metalDark, r.getX(), r.getY(), metalDark, r.getRight(), r.getY(), false);
            pg.addColour(0.28, metalHi);
            pg.addColour(0.55, metalMid);
            g.setGradientFill(pg);
            g.fillRoundedRectangle(r, 2.0f);
            g.setColour(juce::Colour(0x35ffffff));
            g.drawRoundedRectangle(r, 2.0f, 0.7f);
        };

        switch (vs.internals)
        {
            case InternalStyle::PerforatedMesh:
            {
                drawMetallicBox(plateRect);
                // Fine staggered perforated mesh holes
                g.setColour(juce::Colour(0xff08080a));
                const float stepX = 4.2f;
                const float stepY = 4.2f;
                int row = 0;
                for (float y = plateRect.getY() + 4.0f; y < plateRect.getBottom() - 4.0f; y += stepY)
                {
                    const float xShift = (row % 2 == 0) ? 0.0f : (stepX * 0.5f);
                    for (float x = plateRect.getX() + 4.0f + xShift; x < plateRect.getRight() - 4.0f; x += stepX)
                        g.fillEllipse(x, y, 1.8f, 1.8f);
                    ++row;
                }
                break;
            }
            case InternalStyle::SolidDarkShield:
            {
                drawMetallicBox(plateRect);
                // Vertical seam crimp
                g.setColour(juce::Colour(0x40000000));
                g.drawLine(cx, plateRect.getY(), cx, plateRect.getBottom(), 1.5f);
                g.setColour(juce::Colour(0x28ffffff));
                g.drawLine(cx + 1.5f, plateRect.getY(), cx + 1.5f, plateRect.getBottom(), 0.8f);
                break;
            }
            case InternalStyle::RibbedBoxPlate:
            {
                drawMetallicBox(plateRect);
                for (float y = plateRect.getY() + 6.0f; y < plateRect.getBottom() - 6.0f; y += 6.5f)
                {
                    g.setColour(juce::Colour(0x55000000));
                    g.drawLine(plateRect.getX() + 2.0f, y, plateRect.getRight() - 2.0f, y, 1.4f);
                    g.setColour(juce::Colour(0x22ffffff));
                    g.drawLine(plateRect.getX() + 2.0f, y + 1.4f, plateRect.getRight() - 2.0f, y + 1.4f, 0.8f);
                }
                break;
            }
            case InternalStyle::DualTriodePlates:
            {
                const float halfW = plateW * 0.42f;
                drawMetallicBox({ cx - plateW * 0.5f, plateTop, halfW, plateH });
                drawMetallicBox({ cx + plateW * 0.5f - halfW, plateTop, halfW, plateH });
                break;
            }
            case InternalStyle::AsymmetricDualPlates:
            {
                // Left: tall narrow 12AX7 section; Right: wider slightly shorter 12AU7 section
                drawMetallicBox({ cx - plateW * 0.52f, plateTop, plateW * 0.36f, plateH });
                drawMetallicBox({ cx + plateW * 0.06f, plateTop + plateH * 0.08f, plateW * 0.48f, plateH * 0.84f });
                break;
            }
            case InternalStyle::PowerAnodeVents:
            {
                drawMetallicBox(plateRect);
                // Side cooling wings
                g.setColour(metalDark);
                g.fillRect(plateRect.getX() - 4.0f, plateTop + 6.0f, 4.0f, plateH - 12.0f);
                g.fillRect(plateRect.getRight(), plateTop + 6.0f, 4.0f, plateH - 12.0f);
                // Stamped dark vents where internal cathode/heater glow escapes
                g.setColour(juce::Colour(0xff070606));
                for (const auto& pt : geo.ventGlowPoints)
                    g.fillRoundedRectangle(pt.x - 4.5f, pt.y - 6.0f, 9.0f, 12.0f, 2.5f);
                break;
            }
            case InternalStyle::TwinDiodeCans:
            {
                const float canW = plateW * 0.38f;
                const float canH = plateH * 0.72f;
                const float canY = plateTop + plateH * 0.14f;
                drawMetallicBox({ cx - plateW * 0.48f, canY, canW, canH });
                drawMetallicBox({ cx + plateW * 0.10f, canY, canW, canH });
                break;
            }
            case InternalStyle::GatedBeamCage:
            {
                drawMetallicBox(plateRect);
                // Aperture slot down center
                g.setColour(juce::Colour(0xff0a0a0d));
                g.fillRoundedRectangle(cx - 3.5f, plateTop + 5.0f, 7.0f, plateH - 10.0f, 2.0f);
                g.setColour(juce::Colour(0x40ffffff));
                g.drawRoundedRectangle(cx - 3.5f, plateTop + 5.0f, 7.0f, plateH - 10.0f, 2.0f, 0.8f);
                break;
            }
            case InternalStyle::SubminiaturePlate:
            {
                const float subW = gb.getWidth() * 0.48f;
                drawMetallicBox({ cx - subW * 0.5f, plateTop, subW, plateH });
                break;
            }
        }

        // Translucent Mica Discs (top & bottom)
        auto drawMica = [&](float yPos)
        {
            const float mw = gb.getWidth() * 0.90f;
            juce::Rectangle<float> mr(cx - mw * 0.5f, yPos - 3.0f, mw, 6.0f);
            g.setColour(juce::Colour(0x558e887a));
            g.fillRoundedRectangle(mr, 2.5f);
            g.setColour(juce::Colour(0x50d4ccbc));
            g.drawRoundedRectangle(mr, 2.5f, 0.8f);
        };
        drawMica(topMicaY);
        drawMica(botMicaY);

        // Etched Glass Tube Designation
        const float fontSize = std::clamp(gb.getWidth() * 0.17f, 10.0f, 17.0f);
        g.setColour(juce::Colour(0x44d8dce2));
        g.setFont(juce::Font(juce::FontOptions(fontSize).withStyle("Bold")));
        g.drawText(vs.etchedLabel,
                   juce::Rectangle<float>(gb.getX(), gb.getY() + gb.getHeight() * 0.62f, gb.getWidth(), fontSize + 6.0f),
                   juce::Justification::centred, false);

        // Glass Studio Specular Highlights (Left Softbox + Right Rim)
        const float specW = gb.getWidth() * 0.11f;
        juce::ColourGradient leftSpec(juce::Colour(0x42ffffff), gb.getX() + gb.getWidth() * 0.11f, gb.getY(),
                                      juce::Colour(0x05ffffff), gb.getX() + gb.getWidth() * 0.28f, gb.getY(), false);
        g.setGradientFill(leftSpec);
        g.fillRoundedRectangle(gb.getX() + gb.getWidth() * 0.09f, gb.getY() + gb.getHeight() * 0.10f,
                               specW, gb.getHeight() * 0.84f, specW * 0.5f);

        juce::ColourGradient rightRim(juce::Colour(0x00ffffff), gb.getRight() - gb.getWidth() * 0.14f, gb.getY(),
                                      juce::Colour(0x2effffff), gb.getRight() - 2.0f, gb.getY(), false);
        g.setGradientFill(rightRim);
        g.fillRect(gb.getRight() - gb.getWidth() * 0.14f, gb.getY(), gb.getWidth() * 0.14f, gb.getHeight());
    }

    // Crisp outer glass Fresnel outline
    g.setColour(juce::Colour(0x44a8b4c8));
    g.strokePath(geo.glassPath, juce::PathStrokeType(1.3f));
}

void TubeRenderer::paint(juce::Graphics& g)
{
    if (!staticCache.isValid() || cachedW != getWidth() || cachedH != getHeight() || cachedTube != currentTube)
        rebuildStaticCache();

    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight());
    const auto geo = computeGeometry(w, h);
    const auto& gb = geo.glassBounds;

    // Combine heater baseline ("on" state) + saturation boost
    const float heaterFactor = std::clamp((smoothedHeater - 0.25f) / 0.95f, 0.05f, 1.25f);
    const float baseOn = 0.28f * heaterFactor;
    const float satBoost = smoothedSat * 0.92f * std::min(1.1f, heaterFactor);
    const float totalGlow = std::clamp(baseOn + satBoost, 0.0f, 1.25f);

    // 1. Background Ambient Halo on Pure Black
    {
        const float haloR = std::max(gb.getWidth(), gb.getHeight()) * (0.62f + 0.35f * smoothedSat);
        const auto haloCol = juce::Colour(0xffff5d00).withAlpha(std::clamp(0.08f + 0.28f * totalGlow, 0.0f, 0.42f));
        juce::ColourGradient halo(haloCol, geo.centerCore.x, geo.centerCore.y,
                                  juce::Colours::transparentBlack, geo.centerCore.x + haloR, geo.centerCore.y, true);
        g.setGradientFill(halo);
        g.fillEllipse(geo.centerCore.x - haloR, geo.centerCore.y - haloR, haloR * 2.0f, haloR * 2.0f);
    }

    // 2. Draw Cached Photorealistic Tube Static Layer
    if (staticCache.isValid())
        g.drawImage(staticCache, getLocalBounds().toFloat());

    // 3. Real-Time Dynamic Heater & Saturation Glow Inside Glass
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(geo.glassPath);

        const juce::Colour deepAmber(0xffff5a00);
        const juce::Colour hotGold(0xffffb648);
        const juce::Colour whiteCore(0xffffebba);

        const juce::Colour activeGlowCol = deepAmber.interpolatedWith(hotGold, std::clamp(smoothedSat * 1.1f, 0.0f, 1.0f));

        auto drawGlowSpot = [&](juce::Point<float> pt, float radius, float intensity)
        {
            if (intensity <= 0.01f)
                return;
            juce::ColourGradient rg(activeGlowCol.withAlpha(std::clamp(intensity * 0.85f, 0.0f, 0.92f)),
                                    pt.x, pt.y,
                                    juce::Colours::transparentBlack,
                                    pt.x + radius, pt.y, true);
            rg.addColour(0.28, whiteCore.withAlpha(std::clamp(intensity * 0.65f * (0.35f + 0.65f * smoothedSat), 0.0f, 0.88f)));
            g.setGradientFill(rg);
            g.fillEllipse(pt.x - radius, pt.y - radius, radius * 2.0f, radius * 2.0f);
        };

        const float rSpot = gb.getWidth() * (0.28f + 0.22f * smoothedSat);
        drawGlowSpot(geo.topFilament, rSpot, totalGlow * 0.95f);
        drawGlowSpot(geo.bottomFilament, rSpot * 1.05f, totalGlow * 0.95f);
        drawGlowSpot(geo.centerCore, rSpot * 1.25f, totalGlow * (0.35f + 0.65f * smoothedSat));

        for (const auto& vp : geo.ventGlowPoints)
            drawGlowSpot(vp, gb.getWidth() * (0.16f + 0.12f * smoothedSat), totalGlow * 0.90f);

        // Subtle cobalt-violet glass fluorescence on high-B+ beam/power tubes under heavy drive
        const auto& vs = getTubeVisualSpec(currentTube);
        if (vs.supportsBlueFluorescence && smoothedBlue > 0.02f)
        {
            const float blueA = std::clamp(smoothedBlue * 0.30f, 0.0f, 0.32f);
            juce::ColourGradient blueRim(juce::Colour(0xff4a72ff).withAlpha(blueA), gb.getX(), geo.centerCore.y,
                                         juce::Colours::transparentBlack, gb.getX() + gb.getWidth() * 0.36f, geo.centerCore.y, false);
            g.setGradientFill(blueRim);
            g.fillRect(gb);

            juce::ColourGradient blueRimR(juce::Colour(0xff6b5cff).withAlpha(blueA * 0.9f), gb.getRight(), geo.centerCore.y,
                                          juce::Colours::transparentBlack, gb.getRight() - gb.getWidth() * 0.32f, geo.centerCore.y, false);
            g.setGradientFill(blueRimR);
            g.fillRect(gb);
        }
    }

    // 4. Warm Amber Glass Rim Catch-Light When Saturating
    if (smoothedSat > 0.05f)
    {
        g.setColour(juce::Colour(0xffff9a38).withAlpha(std::clamp(smoothedSat * 0.35f, 0.0f, 0.38f)));
        g.strokePath(geo.glassPath, juce::PathStrokeType(1.6f));
    }
}

} // namespace addatube
