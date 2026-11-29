#include <TFile.h>
#include <TProfile.h>
#include <TCanvas.h>
#include <TLegend.h>
#include <TLine.h>
#include <TStyle.h>
#include <TSystem.h>
#include <TGraphErrors.h>
#include <TH1D.h>
#include <iostream>

TGraphErrors* profileToGraph(TProfile* h, double xmin, double xmax, int minEntries=3) {
    auto* g = new TGraphErrors();
    int n = 0;
    for (int i = 1; i <= h->GetNbinsX(); ++i) {
        double x = h->GetBinCenter(i);
        if (x < xmin || x > xmax) continue;
        if (h->GetBinEntries(i) < minEntries) continue;
        g->SetPoint(n, x, h->GetBinContent(i));
        g->SetPointError(n, h->GetBinWidth(i)/2, h->GetBinError(i));
        n++;
    }
    return g;
}

void plot_rechit_comparison() {
    TFile fRH("/eos/home-m/mmarjama/SPRLowPU_2026/v0_rechit/EphemeralZeroBias0/v0_rechit_merged_634.root","READ");
    auto* dir = fRH.GetDirectory("sprLowPUDataAnalyzer");

    gStyle->SetOptStat(0);
    TString outDir = "/eos/home-m/mmarjama/SPRLowPU_2026/v0_rechit/plots";
    gSystem->mkdir(outDir, true);

    double xmin = 3.0, xmax = 15.0;

    for (int isNeg = 0; isNeg <= 1; ++isNeg) {
        const char* charge = isNeg ? "Minus" : "Plus";
        const char* label  = isNeg ? "#pi^{-}" : "#pi^{+}";

        auto* hRaw  = dir->Get<TProfile>(TString("v0CommonKshortPion") + charge + "BarrelRawResponseVsP");
        auto* hPFHC = dir->Get<TProfile>(TString("v0CommonKshortPion") + charge + "BarrelPFHCResponseVsP");
        auto* hPF   = dir->Get<TProfile>(TString("v0CommonKshortPion") + charge + "BarrelPFResponseVsP");
        auto* hRH   = dir->Get<TProfile>(TString("v0CommonKshortPion") + charge + "BarrelRechitResponseVsP");

        if (!hRaw || !hPFHC || !hPF || !hRH) {
            std::cerr << "Missing histograms for " << charge << "\n"; continue;
        }

        auto* gRaw  = profileToGraph(hRaw,  xmin, xmax);
        auto* gPFHC = profileToGraph(hPFHC, xmin, xmax);
        auto* gPF   = profileToGraph(hPF,   xmin, xmax);
        auto* gRH   = profileToGraph(hRH,   xmin, xmax);

        gRaw->SetMarkerStyle(20);  gRaw->SetMarkerColor(kBlue+1);   gRaw->SetLineColor(kBlue+1);
        gPFHC->SetMarkerStyle(21); gPFHC->SetMarkerColor(kGreen+2); gPFHC->SetLineColor(kGreen+2);
        gPF->SetMarkerStyle(22);   gPF->SetMarkerColor(kRed+1);     gPF->SetLineColor(kRed+1);
        gRH->SetMarkerStyle(23);   gRH->SetMarkerColor(kViolet+1);  gRH->SetLineColor(kViolet+1);

        TCanvas c("c","",800,600);
        c.SetLeftMargin(0.14);

        TH1D frame("frame",Form("K^{0}_{S} #rightarrow %s response vs p (barrel);;mean E/p", label),100,xmin,xmax);
        frame.SetMinimum(0.5); frame.SetMaximum(1.5);
        frame.GetYaxis()->SetTitleSize(0.05);
        frame.GetXaxis()->SetTitle("track p [GeV]");
        frame.GetXaxis()->SetTitleSize(0.05);
        frame.Draw();

        gRaw->Draw("P SAME");
        gPFHC->Draw("P SAME");
        gPF->Draw("P SAME");
        gRH->Draw("P SAME");

        TLine line(xmin,1,xmax,1); line.SetLineStyle(2); line.Draw();

        TLegend leg(0.55,0.65,0.90,0.88);
        leg.SetBorderSize(0); leg.SetFillStyle(0);
        leg.AddEntry(gRaw,  "Raw (linked ECAL+HCAL)", "lep");
        leg.AddEntry(gPFHC, "PFHC (calibrated)",      "lep");
        leg.AddEntry(gPF,   "PF candidate",           "lep");
        leg.AddEntry(gRH,   "Rechit (hits&fractions)", "lep");
        leg.Draw();

        TString outName = outDir + "/Rechit_vs_PF_" + charge;
        c.SaveAs(outName + ".pdf");
        c.SaveAs(outName + ".png");
        std::cout << "Saved: " << outName << "\n";

        delete gRaw; delete gPFHC; delete gPF; delete gRH;
    }
}
