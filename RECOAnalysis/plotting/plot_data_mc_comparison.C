
#include <TFile.h>
#include <TProfile.h>
#include <TCanvas.h>
#include <TPad.h>
#include <TLegend.h>
#include <TLine.h>
#include <TStyle.h>
#include <TSystem.h>
#include <TGraphErrors.h>
#include <TH1D.h>
#include <iostream>
#include <cmath>
#include <vector>

// Rebins MC TProfile to match data bin centers
TGraphErrors* profileToGraphRebinned(TProfile* hMC, TProfile* hData,
                                      double xmin, double xmax,
                                      int minEntriesMC=100) {
    auto* g = new TGraphErrors();
    int n = 0;
    for (int id = 1; id <= hData->GetNbinsX(); ++id) {
        double xd = hData->GetBinCenter(id);
        double wd = hData->GetBinWidth(id);
        if (xd < xmin || xd > xmax) continue;
        if (hData->GetBinEntries(id) < 3) continue;

        // Sum MC bins that fall within this data bin
        double sumW = 0, sumWY = 0, sumWY2 = 0;
        double xlo = xd - wd/2, xhi = xd + wd/2;
        for (int im = 1; im <= hMC->GetNbinsX(); ++im) {
            double xm = hMC->GetBinCenter(im);
            if (xm < xlo || xm >= xhi) continue;
            double nm = hMC->GetBinEntries(im);
            if (nm < 1) continue;
            sumW   += nm;
            sumWY  += nm * hMC->GetBinContent(im);
        }
        if (sumW < minEntriesMC) continue;
        double mean = sumWY / sumW;
        double err  = hMC->GetBinError(hMC->FindBin(xd)); // approx
        g->SetPoint(n, xd, mean);
        g->SetPointError(n, wd/2, err);
        n++;
    }
    return g;
}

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

void plot_data_mc_comparison() {
    TFile fData("/eos/home-m/mmarjama/SPRLowPU_2026/v0_pf_matching/EphemeralZeroBias0/v0_pf_matching_merged_634.root","READ");
    TFile fMC_p("/eos/home-m/mmarjama/SPRLowPU_2026/mc_proton/Proton_merged_all.root","READ");
    TFile fMC_pb("/eos/home-m/mmarjama/SPRLowPU_2026/mc_proton/Protonbar_merged_all.root","READ");

    auto* dirData  = fData.GetDirectory("sprLowPUDataAnalyzer");
    auto* dirMC_p  = fMC_p.GetDirectory("sprLowPUDataAnalyzer");
    auto* dirMC_pb = fMC_pb.GetDirectory("sprLowPUDataAnalyzer");

    gStyle->SetOptStat(0);
    TString outDir = "/eos/home-m/mmarjama/SPRLowPU_2026/mc_proton/plots";
    gSystem->mkdir(outDir, true);

    double xmin = 3.0, xmax = 20.0;

    struct PlotDef {
        const char* dataProtonHist;
        const char* dataAProtonHist;
        const char* mcHist;
        const char* title;
        const char* yTitle;
        const char* outSuffix;
    };

    std::vector<PlotDef> plots = {
        {"v0CommonLambdaProtonRawResponseVsP",
         "v0CommonAntiLambdaAntiprotonRawResponseVsP",
         "meanLinkedECALPlusHCALResponseVsP",
         "Raw response (linked ECAL+HCAL E/p)",
         "mean (E_{ECAL}+E_{HCAL})/p", "Raw"},
        {"v0CommonLambdaProtonPFHCResponseVsP",
         "v0CommonAntiLambdaAntiprotonPFHCResponseVsP",
         "meanPFHadronCalibratedLinkedECALPlusHCALResponseVsP",
         "PFHC response (calibrated ECAL+HCAL E/p)",
         "mean (E_{ECAL,cal}+E_{HCAL,cal})/p", "PFHC"},
        {"v0CommonLambdaProtonPFResponseVsP",
         "v0CommonAntiLambdaAntiprotonPFResponseVsP",
         "meanPFCandidateECALPlusHCALResponseVsPVarBins",
         "PF candidate response (E/p)",
         "mean (E^{PF}_{ECAL}+E^{PF}_{HCAL})/p", "PF"},
    };

    for (auto& pl : plots) {
        for (int isAnti = 0; isAnti <= 1; ++isAnti) {
            const char* dataHistName = isAnti ? pl.dataAProtonHist : pl.dataProtonHist;
            auto* dirMC = isAnti ? dirMC_pb : dirMC_p;
            const char* pLabel    = isAnti ? "Anti-proton" : "Proton";
            const char* dataLabel = isAnti ?
                "Data (#bar{#Lambda} #rightarrow #bar{p}#pi^{+})" :
                "Data (#Lambda #rightarrow p#pi^{-})";
            const char* mcLabel = isAnti ? "MC Anti-proton" : "MC Proton";

            auto* hDataP = dirData->Get<TProfile>(dataHistName);
            auto* hMC    = dirMC->Get<TProfile>(pl.mcHist);
            if (!hDataP || !hMC) { std::cerr << "Missing: " << dataHistName << "\n"; continue; }

            auto* gData = profileToGraph(hDataP, xmin, xmax, 3);
            auto* gMC   = profileToGraphRebinned(hMC, hDataP, xmin, xmax, 50);

            gData->SetMarkerStyle(20); gData->SetMarkerColor(kBlack);   gData->SetLineColor(kBlack);
            gMC->SetMarkerStyle(21);   gMC->SetMarkerColor(kRed+1);     gMC->SetLineColor(kRed+1);

            TCanvas c("c","",900,850);
            TPad upper("upper","",0.0,0.34,1.0,1.0);
            TPad lower("lower","",0.0,0.0,1.0,0.34);
            upper.SetBottomMargin(0.03); upper.SetLeftMargin(0.14); upper.SetTopMargin(0.08);
            lower.SetTopMargin(0.03);   lower.SetBottomMargin(0.30); lower.SetLeftMargin(0.14);
            upper.Draw(); lower.Draw();
            upper.cd();

            TH1D frame("frame",Form("%s: %s;;%s",pLabel,pl.title,pl.yTitle),100,xmin,xmax);
            frame.SetMinimum(0.5); frame.SetMaximum(1.5);
            frame.GetXaxis()->SetLabelSize(0); frame.GetXaxis()->SetTitleSize(0);
            frame.GetYaxis()->SetTitleSize(0.055); frame.GetYaxis()->SetLabelSize(0.045);
            frame.Draw();
            gMC->Draw("P SAME");
            gData->Draw("P SAME");
            TLine line1(xmin,1,xmax,1); line1.SetLineStyle(2); line1.Draw();

            TLegend leg(0.50,0.73,0.88,0.89);
            leg.SetBorderSize(0); leg.SetFillStyle(0);
            leg.AddEntry(gData, dataLabel, "lep");
            leg.AddEntry(gMC,   mcLabel,   "lep");
            leg.Draw();

            lower.cd();
            TGraphErrors* ratio = new TGraphErrors();
            int nr = 0;
            for (int i = 0; i < gData->GetN(); ++i) {
                double xd, yd;
                gData->GetPoint(i, xd, yd);
                double mcVal = -1, minDx = 999;
                for (int j = 0; j < gMC->GetN(); ++j) {
                    double xm, ym;
                    gMC->GetPoint(j, xm, ym);
                    if (std::abs(xm-xd) < minDx) { minDx = std::abs(xm-xd); mcVal = ym; }
                }
                if (mcVal > 0 && yd > 0 && minDx < 1.0) {
                    ratio->SetPoint(nr, xd, yd/mcVal);
                    ratio->SetPointError(nr, gData->GetErrorX(i), gData->GetErrorY(i)/mcVal);
                    nr++;
                }
            }
            ratio->SetMarkerStyle(20); ratio->SetMarkerColor(kBlack); ratio->SetLineColor(kBlack);

            TH1D frameR("frameR",";track p [GeV];Data/MC",100,xmin,xmax);
            frameR.SetMinimum(0.7); frameR.SetMaximum(1.3);
            frameR.GetXaxis()->SetTitleSize(0.11); frameR.GetXaxis()->SetLabelSize(0.09);
            frameR.GetYaxis()->SetTitleSize(0.09); frameR.GetYaxis()->SetLabelSize(0.075);
            frameR.GetYaxis()->SetTitleOffset(0.65); frameR.GetYaxis()->SetNdivisions(505);
            frameR.Draw();
            TLine line2(xmin,1,xmax,1); line2.SetLineStyle(2); line2.Draw();
            ratio->Draw("P SAME");

            c.cd();
            TString outName = outDir + "/DataMC_" + pl.outSuffix + "_" + (isAnti ? "Antiproton" : "Proton");
            c.SaveAs(outName + ".pdf");
            c.SaveAs(outName + ".png");
            std::cout << "Saved: " << outName << "\n";
            delete gData; delete gMC; delete ratio;
        }
    }
}
