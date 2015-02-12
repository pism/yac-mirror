package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.BorderLayout;
import java.awt.Component;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.beans.PropertyChangeEvent;
import java.beans.PropertyChangeListener;
import java.text.NumberFormat;

import javax.swing.Box;
import javax.swing.BoxLayout;
import javax.swing.JCheckBox;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.model.Connection;
import de.mpg.mpimet.yacgui.model.Model.DataCollection;
import de.mpg.mpimet.yacgui.ui.dialog.collector.Collector;
import de.mpg.mpimet.yacgui.utils.Default;
import de.mpg.mpimet.yacgui.xml.DebugMode;

public class MoreTabPanel extends TabPanel {

	private static final long serialVersionUID = -4615817689584953223L;

	private static final String TITLE_MORE = "More";
	private static final String LABEL_DEBUG_MODE = "Debug mode: ";
	private static final String LABEL_ENFORCE_WRITE_RESTART = "Enforce write restart: ";
	private static final String LABEL_MASK_VALUE = "Mask value (optional): ";
	private static final String CHECKBOX_BEFORE_INTERPOLATION = " at source before interpolation";
	private static final String CHECKBOX_AFTER_INTERPOLATION = " at source after interpolation";
	private static final String CHECKBOX_AT_TARGET = " at target";
	private static final String CHECKBOX_ENFORCE_WRITE_RESTART = " enforce write-restart";

	private Double maskValue = Default.MASK_VALUE;
	private DebugMode debugMode = Default.DEBUG_MODE;
	private boolean enforceWriteRestart = Default.ENFORCE_WRITE_RESTART;
	
	private JCheckBox maskValueCheckBox;
	private JFormattedTextField maskValueTextField;

	public MoreTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName,
			String grid1, String grid2, DataCollection collection) {
		super(collector, connection, listener, transientStandardName, grid1,
				grid2, collection);
		this.maskValue = collection.maskValue;
		this.debugMode = collection.debugMode;
		this.enforceWriteRestart = collection.enforceWriteRestart;
		createLayout();
	}

	@Override
	protected void collect() {
		saveMaskValue();
		GuiController.getInstance().setCouplingData(connection, maskValue,
				debugMode, enforceWriteRestart);
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_MORE);

		// center
		JPanel center = createCenterPanel();
		JPanel timestepOptionsPanel = createMoreOptionsPanel();
		center.add(timestepOptionsPanel);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
	}

	private JPanel createMoreOptionsPanel() {
		JPanel moreOptionsPanel = new JPanel();
		moreOptionsPanel.setLayout(new BoxLayout(moreOptionsPanel,
				BoxLayout.PAGE_AXIS));
		
		// debug mode
		JPanel debugModePanel = new JPanel();
		debugModePanel.setLayout(new BoxLayout(debugModePanel,
				BoxLayout.PAGE_AXIS));
		JLabel debugModeLabel = new JLabel(LABEL_DEBUG_MODE);
		debugModeLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		debugModeLabel.setBorder(new EmptyBorder(5, 5, 5, 5));
		debugModePanel.add(debugModeLabel);
		
		// at source before interpolation
		final JCheckBox atSourceBeforeInterpolationCheckBox = 
				new JCheckBox(CHECKBOX_BEFORE_INTERPOLATION);
		atSourceBeforeInterpolationCheckBox.setAlignmentX(
				Component.CENTER_ALIGNMENT);
		atSourceBeforeInterpolationCheckBox.setSelected(debugMode
				.isAtSourceBeforeInterpolation());
		atSourceBeforeInterpolationCheckBox.addActionListener(
				new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				debugMode.setAtSourceBeforeInterpolation(
						atSourceBeforeInterpolationCheckBox.isSelected());
			}
		});
		debugModePanel.add(atSourceBeforeInterpolationCheckBox);
		
		// at source after interpolation
		final JCheckBox atSourceAfterInterpolationCheckBox = 
				new JCheckBox(CHECKBOX_AFTER_INTERPOLATION);
		atSourceAfterInterpolationCheckBox.setAlignmentX(
				Component.CENTER_ALIGNMENT);
		atSourceAfterInterpolationCheckBox.setSelected(debugMode
				.isAtSourceAfterInterpolation());
		atSourceAfterInterpolationCheckBox.addActionListener(
				new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				debugMode.setAtSourceAfterInterpolation(
						atSourceAfterInterpolationCheckBox.isSelected());
			}
		});
		debugModePanel.add(atSourceAfterInterpolationCheckBox);
		
		// at target
		final JCheckBox atTargetCheckBox = new JCheckBox(CHECKBOX_AT_TARGET);
		atTargetCheckBox.setAlignmentX(Component.CENTER_ALIGNMENT);
		atTargetCheckBox.setSelected(debugMode.isAtTarget());
		atTargetCheckBox.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent e) {
				debugMode.setAtTarget(atTargetCheckBox.isSelected());
			}
		});
		debugModePanel.add(atTargetCheckBox);

		// enforce write-restart
		JPanel enforceWriteRestartPanel = new JPanel();
		enforceWriteRestartPanel.setLayout(new BoxLayout(
				enforceWriteRestartPanel, BoxLayout.PAGE_AXIS));
		JLabel enforceWriteRestartLabel = 
				new JLabel(LABEL_ENFORCE_WRITE_RESTART);
		enforceWriteRestartLabel.setAlignmentX(Component.CENTER_ALIGNMENT);
		enforceWriteRestartPanel.add(enforceWriteRestartLabel);
		final JCheckBox enforceWriteRestartCheckBox = new JCheckBox(
				CHECKBOX_ENFORCE_WRITE_RESTART);
		enforceWriteRestartCheckBox.setAlignmentX(Component.CENTER_ALIGNMENT);
		enforceWriteRestartCheckBox.setSelected(enforceWriteRestart);
		enforceWriteRestartCheckBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent e) {
				enforceWriteRestart = enforceWriteRestartCheckBox.isSelected();
			}
		});
		enforceWriteRestartPanel.add(enforceWriteRestartCheckBox);
		
		// mask value checkbox
		JPanel maskPanel = new JPanel();
		maskValueCheckBox = new JCheckBox(LABEL_MASK_VALUE);
		maskValueCheckBox.setSelected(maskValue != null);
		maskPanel.add(maskValueCheckBox);
		
		// mask value input
		NumberFormat format = NumberFormat.getNumberInstance();
		format.setMinimumFractionDigits(1);
		maskValueTextField = new JFormattedTextField(format);
		maskValueTextField.setColumns(10);
		maskValueTextField.setHorizontalAlignment(JTextField.RIGHT);
		if (maskValue != null) {
			maskValueTextField.setValue(new Double(maskValue));
			maskValueTextField.setEnabled(true);
		} else {
			maskValueTextField.setValue(new Double(0.0));
			maskValueTextField.setEnabled(false);
		}		
		maskPanel.add(maskValueTextField);
		
		// mask value checkbox action listener
		maskValueCheckBox.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				maskValueTextField.setEnabled(maskValueCheckBox.isSelected());
				saveMaskValue();
			}
		});
		
		// mask value input action listener
		maskValueTextField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {
				saveMaskValue();
			}
		});
		
		moreOptionsPanel.add(debugModePanel);
		moreOptionsPanel.add(Box.createVerticalGlue());
		moreOptionsPanel.add(enforceWriteRestartPanel);
		moreOptionsPanel.add(Box.createVerticalGlue());
		moreOptionsPanel.add(maskPanel);
		return moreOptionsPanel;
	}

	private void saveMaskValue() {
		if (maskValueCheckBox.isSelected()) {
			maskValue = ((Number) maskValueTextField.getValue()).doubleValue();
		} else {
			maskValue = null;
		}
	}
}
