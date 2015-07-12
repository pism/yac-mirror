package de.mpg.mpimet.yacgui.ui.dialog;

import javax.swing.JDialog;
import javax.swing.JTabbedPane;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.AbstractTab.onCouplingDialogEventsListener;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.InterpolationsTab;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.MoreTab;
import de.mpg.mpimet.yacgui.ui.dialog.tabpanel.TimestepTab;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.TransientCouple;

public class CouplingDialog extends JDialog implements onCouplingDialogEventsListener {
	
	private static final long serialVersionUID = 5283512859321606370L;
	
	private static final String INTERPOLATION = "Interpolation";
	private static final String TIMESTEP = "Timestep";
	private static final String MORE = "More";
	
	private InterpolationsTab interpolationsTab;
	private TimestepTab timestepTab;
	private MoreTab moreTab;
	
	private TransientCouple transientCouple;
	
	public CouplingDialog(String dialogCaption, String dialogDescription, TransientCouple transientCouple,
			TimestepUnit timestepUnit) {
		super((JDialog) null, true);
		
		this.transientCouple = transientCouple;
		
		setTitle(dialogCaption);
		
		interpolationsTab = new InterpolationsTab(this, dialogDescription, transientCouple);
		timestepTab = new TimestepTab(this, dialogDescription, transientCouple, timestepUnit);
		moreTab = new MoreTab(this, dialogDescription, transientCouple);
		
		JTabbedPane tabbedPane = new JTabbedPane();
		tabbedPane.addTab(INTERPOLATION, interpolationsTab);
		tabbedPane.addTab(TIMESTEP, timestepTab);
		tabbedPane.addTab(MORE, moreTab);
		setContentPane(tabbedPane);
		pack();
	}

	@Override
	public void updateWindowSize() {
		pack();
	}

	@Override
	public void onSaveButtonClick() {
		collectAllParams();
		GuiController.getInstance().setTransientCoupleData(transientCouple);
	}
	
	public void collectAllParams() {
		interpolationsTab.collectData();
		timestepTab.collectData();
		moreTab.collectData();
	}

	@Override
	public void onLoadDefaultButtonClickListener() {
		
		TransientCouple defTransientCouple = GuiController.getInstance().getDefaultCouplingParams();
		
		if (defTransientCouple != null) {
			transientCouple.loadTransientCoupleData(defTransientCouple);
			
			interpolationsTab.loadParameters();
			timestepTab.loadParameters();
			moreTab.loadParameters();
		}
	}
	
	@Override
	public void onSaveDefaultButtonClickListener() {
		collectAllParams();
		GuiController.getInstance().setDefaultCouplingParams(transientCouple);
	}
}
